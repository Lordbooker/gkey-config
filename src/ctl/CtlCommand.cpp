// SPDX-FileCopyrightText: 2026 Lordbooker
// SPDX-License-Identifier: GPL-2.0-only

#include "CtlCommand.h"

#include "LcdPages.h"

#include <QHash>
#include <QJsonArray>
#include <QRegularExpression>

namespace Ctl {

namespace {

std::unexpected<QString> fail(const QString &message)
{
    return std::unexpected(message);
}

// A whole decimal number, else nullopt.
std::optional<int> number(const QString &text)
{
    bool ok = false;
    const int value = text.toInt(&ok);
    return ok ? std::optional<int>(value) : std::nullopt;
}

std::expected<std::array<int, 3>, QString> parseColour(const QStringList &args)
{
    if (args.size() == 1) {
        static const QRegularExpression hex(QStringLiteral("^#?([0-9a-fA-F]{6})$"));
        const QRegularExpressionMatch match = hex.match(args.first());
        if (!match.hasMatch())
            return fail(QStringLiteral("backlight: expected R G B, #RRGGBB or reset"));
        const QString digits = match.captured(1);
        std::array<int, 3> rgb{};
        for (size_t i = 0; i < rgb.size(); ++i)
            rgb.at(i) = digits.mid(static_cast<qsizetype>(i) * 2, 2).toInt(nullptr, 16);
        return rgb;
    }
    if (args.size() != 3)
        return fail(QStringLiteral("backlight: expected R G B, #RRGGBB or reset"));
    std::array<int, 3> rgb{};
    for (int i = 0; i < 3; ++i) {
        const std::optional<int> value = number(args.at(i));
        if (!value || *value < 0 || *value > 255)
            return fail(QStringLiteral("backlight: \"%1\" is not a value from 0 to 255").arg(args.at(i)));
        rgb.at(static_cast<size_t>(i)) = *value;
    }
    return rgb;
}

std::expected<Command, QString> parseLcd(Command command, QStringList args)
{
    if (args.isEmpty())
        return fail(QStringLiteral("lcd: expected \"text\" or \"page\""));
    const QString what = args.takeFirst();
    if (what == u"page") {
        if (args.size() != 1)
            return fail(QStringLiteral("lcd page: expected one page name"));
        const QString &page = args.first();
        if (page != u"next" && page != u"previous" && !LcdPages::allPages().contains(page))
            return fail(QStringLiteral("lcd page: unknown page \"%1\" (next, previous, %2)")
                            .arg(page, LcdPages::allPages().join(QStringLiteral(", "))));
        command.verb = Verb::LcdPage;
        command.args = args;
        return command;
    }
    if (what != u"text")
        return fail(QStringLiteral("lcd: unknown subcommand \"%1\"").arg(what));

    command.verb = Verb::LcdText;
    bool options = true;
    while (!args.isEmpty()) {
        const QString arg = args.takeFirst();
        if (options && arg == u"--") {
            options = false;
        } else if (options && (arg == u"-s" || arg == u"--seconds")) {
            const std::optional<int> seconds = args.isEmpty() ? std::nullopt : number(args.takeFirst());
            if (!seconds || *seconds < 0)
                return fail(QStringLiteral("lcd text: --seconds needs a number of 0 or more"));
            command.value = *seconds;
        } else if (options && arg.startsWith(u"--seconds=")) {
            const std::optional<int> seconds = number(arg.mid(10));
            if (!seconds || *seconds < 0)
                return fail(QStringLiteral("lcd text: --seconds needs a number of 0 or more"));
            command.value = *seconds;
        } else if (options && arg.size() > 1 && arg.startsWith(u'-')) {
            return fail(
                QStringLiteral("lcd text: unknown option \"%1\" (use -- before text that starts with -)").arg(arg));
        } else {
            command.args.append(arg);
        }
    }
    if (command.args.isEmpty())
        return fail(QStringLiteral("lcd text: expected the text (one argument per line, or - for stdin)"));
    if (command.args.contains(QStringLiteral("-")) && command.args.size() > 1)
        return fail(QStringLiteral("lcd text: - (stdin) cannot be combined with other lines"));
    return command;
}

std::expected<Command, QString> parseCommand(Command command, const QString &verb, QStringList args)
{
    const auto noArguments = [&args, &verb] -> std::expected<void, QString> {
        if (!args.isEmpty())
            return fail(QStringLiteral("%1: unexpected argument \"%2\"").arg(verb, args.first()));
        return {};
    };

    if (verb == u"help") {
        command.verb = Verb::Help;
        return command;
    }
    if (verb == u"status") {
        command.verb = Verb::Status;
        if (!args.isEmpty() && args.first() == u"--json") {
            command.json = true;
            args.removeFirst();
        }
        if (auto ok = noArguments(); !ok)
            return std::unexpected(ok.error());
        return command;
    }
    static const QHash<QString, Verb> plain{{QStringLiteral("profiles"), Verb::Profiles},
                                            {QStringLiteral("macros"), Verb::Macros},
                                            {QStringLiteral("calibrate"), Verb::Calibrate},
                                            {QStringLiteral("reload"), Verb::Reload}};
    if (const auto it = plain.constFind(verb); it != plain.constEnd()) {
        command.verb = it.value();
        if (auto ok = noArguments(); !ok)
            return std::unexpected(ok.error());
        return command;
    }
    if (verb == u"profile") {
        command.verb = Verb::Profile;
        if (args.size() > 1)
            return fail(QStringLiteral("profile: expected one name (quote names with spaces)"));
        command.hasValue = !args.isEmpty();
        command.args = args;
        return command;
    }
    if (verb == u"mode") {
        command.verb = Verb::Mode;
        if (args.isEmpty())
            return command;
        QString text = args.first();
        if (text.startsWith(u'M') || text.startsWith(u'm'))
            text.remove(0, 1);
        const std::optional<int> mode = number(text);
        if (args.size() > 1 || !mode || *mode < 1 || *mode > 3)
            return fail(QStringLiteral("mode: expected 1, 2 or 3"));
        command.hasValue = true;
        command.value = *mode;
        return command;
    }
    if (verb == u"backlight") {
        if (args.size() == 1 && args.first() == u"reset") {
            command.verb = Verb::BacklightReset;
            return command;
        }
        auto rgb = parseColour(args);
        if (!rgb)
            return std::unexpected(rgb.error());
        command.verb = Verb::Backlight;
        command.rgb = *rgb;
        return command;
    }
    if (verb == u"macro") {
        if (args.size() == 2 && args.first() == u"run") {
            command.verb = Verb::MacroRun;
            command.args = {args.at(1)};
            return command;
        }
        if (args.size() == 1 && args.first() == u"stop") {
            command.verb = Verb::MacroStop;
            return command;
        }
        return fail(QStringLiteral("macro: expected \"run NAME\" or \"stop\""));
    }
    if (verb == u"lcd")
        return parseLcd(command, args);
    if (verb == u"record") {
        if (args.size() != 1 || (args.first() != u"on" && args.first() != u"off"))
            return fail(QStringLiteral("record: expected on or off"));
        command.verb = Verb::Record;
        command.on = args.first() == u"on";
        return command;
    }
    return fail(QStringLiteral("unknown command \"%1\" (see gkeyctl --help)").arg(verb));
}

QStringList stringList(const QJsonValue &value)
{
    QStringList list;
    for (const auto &item : value.toArray())
        list.append(item.toString());
    return list;
}

QStringList connectedModels(const QJsonObject &status)
{
    QStringList models;
    for (const auto &device : status.value(u"devices").toArray()) {
        const QString model = device.toObject().value(u"model").toString();
        if (!model.isEmpty() && !models.contains(model))
            models.append(model);
    }
    return models;
}

}

std::expected<Command, QString> parse(const QStringList &arguments)
{
    Command command;
    QStringList args = arguments;
    // Global options before the command.
    while (!args.isEmpty() && args.first().startsWith(u'-')) {
        const QString option = args.takeFirst();
        if (option == u"-h" || option == u"--help") {
            command.verb = Verb::Help;
            return command;
        }
        if (option == u"-V" || option == u"--version") {
            command.verb = Verb::Version;
            return command;
        }
        if (option == u"-m" || option == u"--model") {
            if (args.isEmpty() || args.first().isEmpty())
                return fail(QStringLiteral("%1 needs a model id (e.g. g13)").arg(option));
            command.model = args.takeFirst();
        } else if (option.startsWith(u"--model=")) {
            command.model = option.mid(8);
            if (command.model.isEmpty())
                return fail(QStringLiteral("--model needs a model id (e.g. g13)"));
        } else {
            return fail(QStringLiteral("unknown option \"%1\" (see gkeyctl --help)").arg(option));
        }
    }
    if (args.isEmpty())
        return fail(QStringLiteral("no command given (see gkeyctl --help)"));
    const QString verb = args.takeFirst();
    return parseCommand(command, verb, args);
}

QString usage()
{
    return QStringLiteral("Usage: gkeyctl [--model ID] COMMAND [ARGUMENTS]\n"
                          "\n"
                          "Controls the gkey-config daemon (gkeyd) over D-Bus.\n"
                          "\n"
                          "Commands:\n"
                          "  status [--json]            daemon, devices, profiles and macros\n"
                          "  profiles                   profiles of the device\n"
                          "  profile [NAME|next|previous]\n"
                          "                             switch the profile, or print the active one\n"
                          "  mode [1|2|3]               switch the layer M1-M3, or print the active one\n"
                          "  backlight R G B | #RRGGBB  set the backlight colour until the next profile change\n"
                          "  backlight reset            back to the colour of the profile\n"
                          "  macros                     macros of the library\n"
                          "  macro run NAME             play a macro once\n"
                          "  macro stop                 stop the macros started with \"macro run\"\n"
                          "  lcd text [-s SECONDS] LINE...\n"
                          "                             show text on the LCD, one argument per line;\n"
                          "                             \"-\" reads the lines from standard input\n"
                          "  lcd page PAGE              show an LCD page (next, previous, %1)\n"
                          "  record on|off              start or stop macro recording (MR LED)\n"
                          "  calibrate                  take the stick position as rest position (G13)\n"
                          "  reload                     read profiles and macros again\n"
                          "\n"
                          "Options:\n"
                          "  -m, --model ID             device model (g11, g13, g15, g15v2, g510); needed for\n"
                          "                             profiles, profile, mode, backlight and calibrate when\n"
                          "                             not exactly one device is connected\n"
                          "  -h, --help                 this help\n"
                          "  -V, --version              version\n"
                          "\n"
                          "Every command except status starts the daemon if it is not running.\n"
                          "Exit status: 0 done, 1 refused by the daemon or nothing found, 2 wrong command line,\n"
                          "3 daemon not running or not answering.\n")
        .arg(LcdPages::allPages().join(QStringLiteral(", ")));
}

std::expected<QString, QString> chooseModel(const QJsonObject &status, const QString &requested)
{
    const QJsonObject models = status.value(u"models").toObject();
    if (!requested.isEmpty()) {
        if (!models.contains(requested))
            return fail(QStringLiteral("unknown model \"%1\" (known: %2)")
                            .arg(requested, models.keys().join(QStringLiteral(", "))));
        return requested;
    }
    const QStringList connected = connectedModels(status);
    if (connected.isEmpty())
        return fail(QStringLiteral("no device connected; choose one with --model"));
    if (connected.size() > 1)
        return fail(QStringLiteral("several devices connected (%1); choose one with --model")
                        .arg(connected.join(QStringLiteral(", "))));
    return connected.first();
}

std::expected<QString, QString> resolveProfile(const QJsonObject &status, const QString &model, const QString &target)
{
    const QJsonObject info = status.value(u"models").toObject().value(model).toObject();
    const QStringList names = stringList(info.value(u"profiles"));
    if (names.isEmpty())
        return fail(QStringLiteral("%1: no profiles (is the device connected?)").arg(model));

    if (target == u"next" || target == u"previous") {
        const qsizetype current = names.indexOf(info.value(u"profile").toString());
        const qsizetype count = names.size();
        const qsizetype index = target == u"next" ? (current + 1) % count : (current - 1 + count) % count;
        return names.at(index);
    }
    if (names.contains(target))
        return target;
    QStringList matches;
    for (const QString &name : names) {
        if (name.compare(target, Qt::CaseInsensitive) == 0)
            matches.append(name);
    }
    if (matches.size() == 1)
        return matches.first();
    if (matches.isEmpty())
        return fail(QStringLiteral("%1: no profile \"%2\" (profiles: %3)")
                        .arg(model, target, names.join(QStringLiteral(", "))));
    return fail(QStringLiteral("%1: \"%2\" matches several profiles (%3)")
                    .arg(model, target, matches.join(QStringLiteral(", "))));
}

QString formatStatus(const QJsonObject &status)
{
    QStringList lines;
    lines.append(QStringLiteral("gkeyd %1").arg(status.value(u"version").toString()));

    const QJsonObject models = status.value(u"models").toObject();
    const QJsonArray devices = status.value(u"devices").toArray();
    if (devices.isEmpty())
        lines.append(QStringLiteral("No device connected."));
    for (const auto &value : devices) {
        const QJsonObject device = value.toObject();
        const QString id = device.value(u"model").toString();
        const QJsonObject model = models.value(id).toObject();
        lines.append(QString());
        lines.append(QStringLiteral("%1 (%2)").arg(model.value(u"name").toString(id), id));
        if (!model.value(u"tested").toBool(true))
            lines.last() += QStringLiteral(", untested");
        if (model.contains(u"profile"))
            lines.append(QStringLiteral("  profile: %1, layer M%2")
                             .arg(model.value(u"profile").toString())
                             .arg(model.value(u"mode").toInt()));
        const QStringList profiles = stringList(model.value(u"profiles"));
        if (!profiles.isEmpty())
            lines.append(QStringLiteral("  profiles: %1").arg(profiles.join(QStringLiteral(", "))));
        if (device.contains(u"lcdPage"))
            lines.append(QStringLiteral("  LCD page: %1").arg(device.value(u"lcdPage").toString()));
        if (const QJsonArray center = device.value(u"stickCenter").toArray(); center.size() == 2)
            lines.append(
                QStringLiteral("  stick rest position: %1/%2").arg(center.at(0).toInt()).arg(center.at(1).toInt()));
        if (!device.value(u"ledPermission").toBool(true))
            lines.append(QStringLiteral("  LEDs: no permission (group gkey, see the wiki)"));
    }

    lines.append(QString());
    const QStringList macros = stringList(status.value(u"macros"));
    lines.append(QStringLiteral("Macros: %1")
                     .arg(macros.isEmpty() ? QStringLiteral("none") : macros.join(QStringLiteral(", "))));
    lines.append(QStringLiteral("Recording: %1").arg(status.value(u"recording").toBool() ? u"on" : u"off"));
    return lines.join(u'\n') + u'\n';
}

}
