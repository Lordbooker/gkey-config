// SPDX-FileCopyrightText: 2026 Lordbooker
// SPDX-License-Identifier: GPL-2.0-only

#include "CtlCommand.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QTest>

// The parts of gkeyctl without D-Bus: command line, choice of model and
// profile, readable status.
class TestCtlCommand : public QObject {
    Q_OBJECT

private slots:
    void parseValid_data();
    void parseValid();
    void parseInvalid_data();
    void parseInvalid();
    void backlightColours();
    void lcdText();
    void chooseModel();
    void resolveProfile_data();
    void resolveProfile();
    void resolveProfileErrors();
    void formatStatus();
};

namespace {

QJsonObject statusJson(const char *json)
{
    return QJsonDocument::fromJson(QByteArray(json)).object();
}

// Two models known, one G13 connected with three profiles.
QJsonObject oneDevice()
{
    return statusJson(R"({
        "version": "1.10.1", "recording": false,
        "devices": [{"model": "g13", "syspath": "/sys/x", "ledPermission": true, "lcdPage": "clock",
                     "stickCenter": [138, 139]}],
        "models": {
            "g13": {"name": "Logitech G13", "tested": true, "profile": "Default", "mode": 2,
                    "profiles": ["Default", "Gaming", "wow"], "profileDir": "/p"},
            "g510": {"name": "Logitech G510", "tested": false}
        },
        "macros": ["hello"], "macroDir": "/m"
    })");
}

}

void TestCtlCommand::parseValid_data()
{
    QTest::addColumn<QStringList>("arguments");
    QTest::addColumn<int>("verb");
    QTest::addColumn<QString>("model");

    using Ctl::Verb;
    QTest::newRow("help") << QStringList{"--help"} << static_cast<int>(Verb::Help) << QString();
    QTest::newRow("help command") << QStringList{"help"} << static_cast<int>(Verb::Help) << QString();
    QTest::newRow("version") << QStringList{"-V"} << static_cast<int>(Verb::Version) << QString();
    QTest::newRow("status") << QStringList{"status"} << static_cast<int>(Verb::Status) << QString();
    QTest::newRow("profiles") << QStringList{"profiles"} << static_cast<int>(Verb::Profiles) << QString();
    QTest::newRow("profile query") << QStringList{"profile"} << static_cast<int>(Verb::Profile) << QString();
    QTest::newRow("profile model") << QStringList{"-m", "g13", "profile", "WoW"} << static_cast<int>(Verb::Profile)
                                   << QString("g13");
    QTest::newRow("profile model=") << QStringList{"--model=g510", "profile", "next"} << static_cast<int>(Verb::Profile)
                                    << QString("g510");
    QTest::newRow("mode") << QStringList{"mode", "3"} << static_cast<int>(Verb::Mode) << QString();
    QTest::newRow("mode M2") << QStringList{"mode", "M2"} << static_cast<int>(Verb::Mode) << QString();
    QTest::newRow("backlight reset") << QStringList{"backlight", "reset"} << static_cast<int>(Verb::BacklightReset)
                                     << QString();
    QTest::newRow("macros") << QStringList{"macros"} << static_cast<int>(Verb::Macros) << QString();
    QTest::newRow("macro run") << QStringList{"macro", "run", "hello"} << static_cast<int>(Verb::MacroRun) << QString();
    QTest::newRow("macro stop") << QStringList{"macro", "stop"} << static_cast<int>(Verb::MacroStop) << QString();
    QTest::newRow("lcd page") << QStringList{"lcd", "page", "nvidia"} << static_cast<int>(Verb::LcdPage) << QString();
    QTest::newRow("lcd page next") << QStringList{"lcd", "page", "next"} << static_cast<int>(Verb::LcdPage)
                                   << QString();
    QTest::newRow("record") << QStringList{"record", "on"} << static_cast<int>(Verb::Record) << QString();
    QTest::newRow("calibrate") << QStringList{"calibrate"} << static_cast<int>(Verb::Calibrate) << QString();
    QTest::newRow("reload") << QStringList{"reload"} << static_cast<int>(Verb::Reload) << QString();
}

void TestCtlCommand::parseValid()
{
    QFETCH(QStringList, arguments);
    QFETCH(int, verb);
    QFETCH(QString, model);
    const auto command = Ctl::parse(arguments);
    QVERIFY2(command.has_value(), command ? "" : qPrintable(command.error()));
    QCOMPARE(static_cast<int>(command->verb), verb);
    QCOMPARE(command->model, model);
}

void TestCtlCommand::parseInvalid_data()
{
    QTest::addColumn<QStringList>("arguments");
    QTest::newRow("nothing") << QStringList{};
    QTest::newRow("only model") << QStringList{"-m", "g13"};
    QTest::newRow("model without id") << QStringList{"--model"};
    QTest::newRow("empty model=") << QStringList{"--model=", "status"};
    QTest::newRow("unknown option") << QStringList{"--frobnicate", "status"};
    QTest::newRow("unknown command") << QStringList{"frobnicate"};
    QTest::newRow("status extra") << QStringList{"status", "now"};
    QTest::newRow("profile two names") << QStringList{"profile", "a", "b"};
    QTest::newRow("mode 0") << QStringList{"mode", "0"};
    QTest::newRow("mode 4") << QStringList{"mode", "4"};
    QTest::newRow("mode word") << QStringList{"mode", "three"};
    QTest::newRow("backlight 256") << QStringList{"backlight", "0", "256", "0"};
    QTest::newRow("backlight -1") << QStringList{"backlight", "-1", "0", "0"};
    QTest::newRow("backlight two") << QStringList{"backlight", "1", "2"};
    QTest::newRow("backlight bad hex") << QStringList{"backlight", "#12345g"};
    QTest::newRow("macro") << QStringList{"macro"};
    QTest::newRow("macro run no name") << QStringList{"macro", "run"};
    QTest::newRow("lcd") << QStringList{"lcd"};
    QTest::newRow("lcd page unknown") << QStringList{"lcd", "page", "weather"};
    QTest::newRow("lcd text empty") << QStringList{"lcd", "text"};
    QTest::newRow("lcd text bad seconds") << QStringList{"lcd", "text", "-s", "x", "hi"};
    QTest::newRow("lcd text negative") << QStringList{"lcd", "text", "--seconds=-1", "hi"};
    QTest::newRow("lcd text unknown option") << QStringList{"lcd", "text", "-x", "hi"};
    QTest::newRow("lcd text stdin and line") << QStringList{"lcd", "text", "-", "hi"};
    QTest::newRow("record maybe") << QStringList{"record", "maybe"};
    QTest::newRow("reload extra") << QStringList{"reload", "all"};
}

void TestCtlCommand::parseInvalid()
{
    QFETCH(QStringList, arguments);
    const auto command = Ctl::parse(arguments);
    QVERIFY(!command.has_value());
    QVERIFY(!command.error().isEmpty());
}

void TestCtlCommand::backlightColours()
{
    auto command = Ctl::parse({"backlight", "1", "128", "255"});
    QVERIFY(command);
    QCOMPARE(command->verb, Ctl::Verb::Backlight);
    QCOMPARE(command->rgb, (std::array<int, 3>{1, 128, 255}));

    command = Ctl::parse({"backlight", "#3399fF"});
    QVERIFY(command);
    QCOMPARE(command->rgb, (std::array<int, 3>{0x33, 0x99, 0xff}));

    command = Ctl::parse({"backlight", "102030"});
    QVERIFY(command);
    QCOMPARE(command->rgb, (std::array<int, 3>{0x10, 0x20, 0x30}));
}

void TestCtlCommand::lcdText()
{
    auto command = Ctl::parse({"lcd", "text", "-s", "5", "line one", "line two"});
    QVERIFY(command);
    QCOMPARE(command->verb, Ctl::Verb::LcdText);
    QCOMPARE(command->value, 5);
    QCOMPARE(command->args, (QStringList{"line one", "line two"}));

    // "--" lets a line start with a dash; "-" alone is standard input.
    command = Ctl::parse({"lcd", "text", "--", "-5 degrees"});
    QVERIFY(command);
    QCOMPARE(command->args, QStringList{"-5 degrees"});
    QCOMPARE(command->value, 0);

    command = Ctl::parse({"lcd", "text", "--seconds=3", "-"});
    QVERIFY(command);
    QCOMPARE(command->args, QStringList{"-"});
    QCOMPARE(command->value, 3);
}

void TestCtlCommand::chooseModel()
{
    const QJsonObject one = oneDevice();
    QCOMPARE(Ctl::chooseModel(one, QString()).value(), QString("g13"));
    QCOMPARE(Ctl::chooseModel(one, "g510").value(), QString("g510"));   // known, not connected
    QVERIFY(!Ctl::chooseModel(one, "g99").has_value());

    QJsonObject none = one;
    none.insert("devices", QJsonArray());
    QVERIFY(Ctl::chooseModel(none, QString()).error().contains("no device"));
    QCOMPARE(Ctl::chooseModel(none, "g13").value(), QString("g13"));

    // Two G13: still one model.
    QJsonObject twoSame = one;
    twoSame.insert("devices", QJsonArray{QJsonObject{{"model", "g13"}}, QJsonObject{{"model", "g13"}}});
    QCOMPARE(Ctl::chooseModel(twoSame, QString()).value(), QString("g13"));

    QJsonObject twoModels = one;
    twoModels.insert("devices", QJsonArray{QJsonObject{{"model", "g13"}}, QJsonObject{{"model", "g510"}}});
    QVERIFY(Ctl::chooseModel(twoModels, QString()).error().contains("several"));
    QCOMPARE(Ctl::chooseModel(twoModels, "g510").value(), QString("g510"));
}

void TestCtlCommand::resolveProfile_data()
{
    QTest::addColumn<QString>("target");
    QTest::addColumn<QString>("expected");
    // Active profile: Default; order as the daemon lists them.
    QTest::newRow("exact") << "Gaming" << "Gaming";
    QTest::newRow("case") << "GAMING" << "Gaming";
    QTest::newRow("lower") << "WoW" << "wow";
    QTest::newRow("next") << "next" << "Gaming";
    QTest::newRow("previous wraps") << "previous" << "wow";
}

void TestCtlCommand::resolveProfile()
{
    QFETCH(QString, target);
    QFETCH(QString, expected);
    const auto name = Ctl::resolveProfile(oneDevice(), "g13", target);
    QVERIFY2(name.has_value(), name ? "" : qPrintable(name.error()));
    QCOMPARE(*name, expected);
}

void TestCtlCommand::resolveProfileErrors()
{
    QVERIFY(Ctl::resolveProfile(oneDevice(), "g13", "Missing").error().contains("no profile"));
    QVERIFY(Ctl::resolveProfile(oneDevice(), "g510", "Default").error().contains("no profiles"));

    // Two profiles that differ only in case: an exact name works, another spelling is ambiguous.
    QJsonObject status = oneDevice();
    QJsonObject models = status.value("models").toObject();
    QJsonObject g13 = models.value("g13").toObject();
    g13.insert("profiles", QJsonArray{"Game", "game"});
    models.insert("g13", g13);
    status.insert("models", models);
    QCOMPARE(Ctl::resolveProfile(status, "g13", "game").value(), QString("game"));
    QVERIFY(Ctl::resolveProfile(status, "g13", "GAME").error().contains("several"));

    // Next from an active profile that is not in the list: the first one.
    QCOMPARE(Ctl::resolveProfile(status, "g13", "next").value(), QString("Game"));
}

void TestCtlCommand::formatStatus()
{
    const QString text = Ctl::formatStatus(oneDevice());
    QVERIFY(text.startsWith("gkeyd 1.10.1\n"));
    QVERIFY(text.contains("Logitech G13 (g13)\n"));
    QVERIFY(text.contains("  profile: Default, layer M2\n"));
    QVERIFY(text.contains("  profiles: Default, Gaming, wow\n"));
    QVERIFY(text.contains("  LCD page: clock\n"));
    QVERIFY(text.contains("  stick rest position: 138/139\n"));
    QVERIFY(!text.contains("LEDs:"));
    QVERIFY(text.contains("Macros: hello\n"));
    QVERIFY(text.endsWith("Recording: off\n"));

    QJsonObject none = oneDevice();
    none.insert("devices", QJsonArray());
    none.insert("macros", QJsonArray());
    const QString empty = Ctl::formatStatus(none);
    QVERIFY(empty.contains("No device connected."));
    QVERIFY(empty.contains("Macros: none"));
}

QTEST_GUILESS_MAIN(TestCtlCommand)
#include "tst_ctlcommand.moc"
