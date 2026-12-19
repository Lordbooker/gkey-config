// SPDX-FileCopyrightText: 2026 Lordbooker
// SPDX-License-Identifier: GPL-2.0-only

// gkeyctl - command line client of the gkey-config daemon (D-Bus API, docs/CONCEPT.md section 10).

#include "CtlCommand.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusError>
#include <QDBusMessage>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTextStream>

#include <cstdio>

namespace {

const QString Service = QStringLiteral("io.github.lordbooker.GKeyConfig");
const QString Path = QStringLiteral("/io/github/lordbooker/GKeyConfig");
const QString Interface = QStringLiteral("io.github.lordbooker.GKeyConfig1");
// Long enough for the daemon to be started by D-Bus activation.
constexpr int CallTimeoutMs = 10000;
// Text for the LCD from standard input: the page shows a few short lines.
constexpr qint64 MaxStdinBytes = 4096;

QTextStream &out()
{
    static QTextStream stream(stdout);
    return stream;
}

QTextStream &err()
{
    static QTextStream stream(stderr);
    return stream;
}

int error(const QString &message, int code)
{
    err() << "gkeyctl: " << message << '\n';
    err().flush();
    return code;
}

struct Reply {
    bool ok = false;
    QVariantList values;
    QString error;
};

Reply call(const QString &method, const QVariantList &arguments = {}, bool autoStart = true)
{
    QDBusMessage message = QDBusMessage::createMethodCall(Service, Path, Interface, method);
    message.setArguments(arguments);
    message.setAutoStartService(autoStart);
    const QDBusMessage reply = QDBusConnection::sessionBus().call(message, QDBus::Block, CallTimeoutMs);
    if (reply.type() == QDBusMessage::ErrorMessage) {
        // ServiceUnknown: activation failed or not installed; NameHasNoOwner: not running, no activation asked.
        if (reply.errorName() == u"org.freedesktop.DBus.Error.ServiceUnknown" ||
            reply.errorName() == u"org.freedesktop.DBus.Error.NameHasNoOwner")
            return {false, {}, QStringLiteral("the daemon gkeyd is not running")};
        return {false, {}, QStringLiteral("%1: %2").arg(reply.errorName(), reply.errorMessage())};
    }
    return {true, reply.arguments(), {}};
}

// Calls a method that answers with a bool; false means refused.
int callBool(const QString &method, const QVariantList &arguments, const QString &refused)
{
    const Reply reply = call(method, arguments);
    if (!reply.ok)
        return error(reply.error, Ctl::ExitUnreachable);
    if (reply.values.isEmpty() || !reply.values.first().toBool())
        return error(refused, Ctl::ExitFailed);
    return Ctl::ExitOk;
}

int callVoid(const QString &method, const QVariantList &arguments = {})
{
    const Reply reply = call(method, arguments);
    return reply.ok ? Ctl::ExitOk : error(reply.error, Ctl::ExitUnreachable);
}

std::expected<QJsonObject, int> status(bool autoStart)
{
    const Reply reply = call(QStringLiteral("Status"), {}, autoStart);
    if (!reply.ok)
        return std::unexpected(error(reply.error, Ctl::ExitUnreachable));
    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(reply.values.value(0).toString().toUtf8(), &parseError);
    if (!document.isObject())
        return std::unexpected(
            error(QStringLiteral("unreadable status from the daemon: %1").arg(parseError.errorString()),
                  Ctl::ExitUnreachable));
    return document.object();
}

QString readStdin()
{
    QFile input;
    if (!input.open(stdin, QIODevice::ReadOnly))
        return {};
    QString text = QString::fromUtf8(input.read(MaxStdinBytes));
    if (text.endsWith(u'\n'))
        text.chop(1);
    return text;
}

int run(const Ctl::Command &command)
{
    using Ctl::Verb;
    switch (command.verb) {
    case Verb::Help:
        out() << Ctl::usage();
        return Ctl::ExitOk;
    case Verb::Version:
        out() << "gkeyctl " << GKEY_VERSION << '\n';
        return Ctl::ExitOk;
    case Verb::Status: {
        const auto current = status(false);
        if (!current)
            return current.error();
        if (command.json)
            out() << QJsonDocument(*current).toJson(QJsonDocument::Indented);
        else
            out() << Ctl::formatStatus(*current);
        return Ctl::ExitOk;
    }
    case Verb::Macros: {
        const auto current = status(true);
        if (!current)
            return current.error();
        for (const QJsonValue &name : current->value(u"macros").toArray())
            out() << name.toString() << '\n';
        return Ctl::ExitOk;
    }
    case Verb::MacroRun:
        return callBool(QStringLiteral("RunMacro"), {command.args.first()},
                        QStringLiteral("no macro \"%1\"").arg(command.args.first()));
    case Verb::MacroStop:
        return callVoid(QStringLiteral("StopMacros"));
    case Verb::LcdText: {
        const QString text = command.args == QStringList{QStringLiteral("-")} ? readStdin() : command.args.join(u'\n');
        return callVoid(QStringLiteral("LcdText"), {text, command.value});
    }
    case Verb::LcdPage:
        return callVoid(QStringLiteral("LcdPage"), {command.args.first()});
    case Verb::Record:
        return callVoid(QStringLiteral("SetRecording"), {command.on});
    case Verb::Reload:
        return callVoid(QStringLiteral("Reload"));
    default:
        break;
    }

    // The commands for one model.
    const auto current = status(true);
    if (!current)
        return current.error();
    const auto model = Ctl::chooseModel(*current, command.model);
    if (!model)
        return error(model.error(), Ctl::ExitFailed);
    const QJsonObject info = current->value(u"models").toObject().value(*model).toObject();

    switch (command.verb) {
    case Verb::Profiles:
        for (const QJsonValue &name : info.value(u"profiles").toArray())
            out() << name.toString() << '\n';
        return Ctl::ExitOk;
    case Verb::Profile: {
        if (!command.hasValue) {
            if (!info.contains(u"profile"))
                return error(QStringLiteral("%1: no active profile (is the device connected?)").arg(*model),
                             Ctl::ExitFailed);
            out() << info.value(u"profile").toString() << '\n';
            return Ctl::ExitOk;
        }
        const auto name = Ctl::resolveProfile(*current, *model, command.args.first());
        if (!name)
            return error(name.error(), Ctl::ExitFailed);
        return callBool(QStringLiteral("SetProfile"), {*model, *name},
                        QStringLiteral("%1: the daemon refused profile \"%2\"").arg(*model, *name));
    }
    case Verb::Mode:
        if (!command.hasValue) {
            if (!info.contains(u"mode"))
                return error(QStringLiteral("%1: no active layer (is the device connected?)").arg(*model),
                             Ctl::ExitFailed);
            out() << 'M' << info.value(u"mode").toInt() << '\n';
            return Ctl::ExitOk;
        }
        return callBool(QStringLiteral("SetMode"), {*model, command.value},
                        QStringLiteral("%1: cannot switch the layer (is the device connected?)").arg(*model));
    case Verb::Backlight:
        return callBool(QStringLiteral("SetBacklight"), {*model, command.rgb[0], command.rgb[1], command.rgb[2]},
                        QStringLiteral("%1: cannot set the backlight (is the device connected?)").arg(*model));
    case Verb::BacklightReset:
        return callBool(QStringLiteral("ResetBacklight"), {*model},
                        QStringLiteral("%1: cannot reset the backlight (is the device connected?)").arg(*model));
    case Verb::Calibrate:
        return callBool(QStringLiteral("CalibrateStick"), {*model},
                        QStringLiteral("%1: no stick to calibrate (is a G13 connected?)").arg(*model));
    default:
        return error(QStringLiteral("internal error: command not handled"), Ctl::ExitUsage);
    }
}

}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("gkeyctl"));
    QCoreApplication::setApplicationVersion(QStringLiteral(GKEY_VERSION));

    const auto command = Ctl::parse(QCoreApplication::arguments().mid(1));
    if (!command)
        return error(command.error(), Ctl::ExitUsage);
    if (command->verb != Ctl::Verb::Help && command->verb != Ctl::Verb::Version &&
        !QDBusConnection::sessionBus().isConnected())
        return error(QStringLiteral("no D-Bus session bus"), Ctl::ExitUnreachable);
    const int code = run(*command);
    out().flush();
    return code;
}
