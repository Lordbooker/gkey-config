// SPDX-FileCopyrightText: 2026 Lordbooker
// SPDX-License-Identifier: GPL-2.0-only

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QSignalSpy>
#include <QTest>

// The gkeyctl program against a fake daemon on a private session bus (run
// inside dbus-run-session, see CMakeLists.txt). The fake has the methods of
// the real D-Bus interface (src/daemon/DBusService.h, checked by tst_dbus) and
// records the calls.
//
// While the fake is not registered only "gkeyctl status" is run: it does not
// use D-Bus activation, so an installed gkeyd is never started by this test.
class FakeDaemon : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "io.github.lordbooker.GKeyConfig1")

public:
    QStringList calls;
    QString status;
    bool answer = true;

public slots:
    QString Status()
    {
        calls.append(QStringLiteral("Status"));
        return status;
    }
    bool SetProfile(const QString &model, const QString &name)
    {
        calls.append(QStringLiteral("SetProfile %1 %2").arg(model, name));
        return answer;
    }
    bool SetMode(const QString &model, int mode)
    {
        calls.append(QStringLiteral("SetMode %1 %2").arg(model).arg(mode));
        return answer;
    }
    bool SetBacklight(const QString &model, int red, int green, int blue)
    {
        calls.append(QStringLiteral("SetBacklight %1 %2 %3 %4").arg(model).arg(red).arg(green).arg(blue));
        return answer;
    }
    bool ResetBacklight(const QString &model)
    {
        calls.append(QStringLiteral("ResetBacklight %1").arg(model));
        return answer;
    }
    void Reload() { calls.append(QStringLiteral("Reload")); }
    bool RunMacro(const QString &name)
    {
        calls.append(QStringLiteral("RunMacro %1").arg(name));
        return answer;
    }
    void StopMacros() { calls.append(QStringLiteral("StopMacros")); }
    void SetRecording(bool recording) { calls.append(QStringLiteral("SetRecording %1").arg(recording)); }
    void LcdText(const QString &text, int seconds)
    {
        calls.append(QStringLiteral("LcdText %1 [%2]").arg(seconds).arg(text));
    }
    void LcdPage(const QString &page) { calls.append(QStringLiteral("LcdPage %1").arg(page)); }
    bool CalibrateStick(const QString &model)
    {
        calls.append(QStringLiteral("CalibrateStick %1").arg(model));
        return answer;
    }
};

class TestGkeyctl : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void notRunning();
    void status();
    void statusJson();
    void profile();
    void profileErrors();
    void modeAndBacklight();
    void macros();
    void lcd();
    void lcdStdin();
    void refused();
    void usageError();

private:
    struct Result {
        int code = -1;
        QString out;
        QString err;
    };
    // Runs gkeyctl asynchronously so this process can answer its calls.
    Result run(const QStringList &arguments, const QByteArray &input = {});
    void registerFake();

    FakeDaemon m_fake;
    bool m_registered = false;
};

namespace {

const QString Service = QStringLiteral("io.github.lordbooker.GKeyConfig");
const QString Path = QStringLiteral("/io/github/lordbooker/GKeyConfig");

const char *const StatusJson = R"({
    "version": "1.10.1", "recording": false,
    "devices": [{"model": "g13", "syspath": "/sys/x", "ledPermission": true, "lcdPage": "status"}],
    "models": {
        "g13": {"name": "Logitech G13", "tested": true, "profile": "Default", "mode": 1,
                "profiles": ["Default", "Gaming"], "profileDir": "/p"},
        "g510": {"name": "Logitech G510", "tested": false}
    },
    "macros": ["hello", "copy line"], "macroDir": "/m"
})";

}

TestGkeyctl::Result TestGkeyctl::run(const QStringList &arguments, const QByteArray &input)
{
    QProcess process;
    QSignalSpy finished(&process, &QProcess::finished);
    process.start(QStringLiteral(GKEY_CTL), arguments);
    if (!process.waitForStarted(5000))
        return {};
    if (!input.isEmpty())
        process.write(input);
    process.closeWriteChannel();
    if (!finished.wait(15000))
        return {};
    return {process.exitCode(), QString::fromUtf8(process.readAllStandardOutput()),
            QString::fromUtf8(process.readAllStandardError())};
}

void TestGkeyctl::registerFake()
{
    if (m_registered)
        return;
    QDBusConnection bus = QDBusConnection::sessionBus();
    QVERIFY(bus.registerObject(Path, &m_fake, QDBusConnection::ExportAllSlots));
    QVERIFY(bus.registerService(Service));
    m_registered = true;
}

void TestGkeyctl::initTestCase()
{
    if (!QDBusConnection::sessionBus().isConnected())
        QSKIP("no D-Bus session bus");
}

void TestGkeyctl::init()
{
    m_fake.calls.clear();
    m_fake.status = QString::fromUtf8(StatusJson);
    m_fake.answer = true;
}

void TestGkeyctl::notRunning()
{
    QVERIFY(!m_registered);   // runs first
    const Result result = run({"status"});
    QCOMPARE(result.code, 3);
    QVERIFY2(result.err.contains("not running"), qPrintable(result.err));
    registerFake();
}

void TestGkeyctl::status()
{
    registerFake();
    const Result result = run({"status"});
    QCOMPARE(result.code, 0);
    QVERIFY(result.out.contains("Logitech G13 (g13)"));
    QVERIFY(result.out.contains("profile: Default, layer M1"));
    QCOMPARE(m_fake.calls, QStringList{"Status"});
}

void TestGkeyctl::statusJson()
{
    registerFake();
    const Result result = run({"status", "--json"});
    QCOMPARE(result.code, 0);
    const QJsonObject object = QJsonDocument::fromJson(result.out.toUtf8()).object();
    QCOMPARE(object.value("version").toString(), QString("1.10.1"));

    m_fake.status = QStringLiteral("not json");
    QCOMPARE(run({"status"}).code, 3);
}

void TestGkeyctl::profile()
{
    registerFake();
    Result result = run({"profile"});
    QCOMPARE(result.code, 0);
    QCOMPARE(result.out, QString("Default\n"));

    QCOMPARE(run({"profile", "gaming"}).code, 0);
    QCOMPARE(m_fake.calls.last(), QString("SetProfile g13 Gaming"));
    QCOMPARE(run({"profile", "next"}).code, 0);
    QCOMPARE(m_fake.calls.last(), QString("SetProfile g13 Gaming"));

    result = run({"profiles"});
    QCOMPARE(result.out, QString("Default\nGaming\n"));
}

void TestGkeyctl::profileErrors()
{
    registerFake();
    Result result = run({"profile", "Missing"});
    QCOMPARE(result.code, 1);
    QVERIFY(result.err.contains("no profile \"Missing\""));
    QCOMPARE(m_fake.calls, QStringList{"Status"});   // nothing sent

    result = run({"--model", "g510", "profile", "Default"});
    QCOMPARE(result.code, 1);
    QVERIFY(result.err.contains("no profiles"));

    result = run({"--model", "g99", "mode", "1"});
    QCOMPARE(result.code, 1);
    QVERIFY(result.err.contains("unknown model"));
}

void TestGkeyctl::modeAndBacklight()
{
    registerFake();
    QCOMPARE(run({"mode"}).out, QString("M1\n"));
    QCOMPARE(run({"mode", "M3"}).code, 0);
    QCOMPARE(m_fake.calls.last(), QString("SetMode g13 3"));
    QCOMPARE(run({"backlight", "#ff8000"}).code, 0);
    QCOMPARE(m_fake.calls.last(), QString("SetBacklight g13 255 128 0"));
    QCOMPARE(run({"backlight", "reset"}).code, 0);
    QCOMPARE(m_fake.calls.last(), QString("ResetBacklight g13"));
    QCOMPARE(run({"calibrate"}).code, 0);
    QCOMPARE(m_fake.calls.last(), QString("CalibrateStick g13"));
}

void TestGkeyctl::macros()
{
    registerFake();
    QCOMPARE(run({"macros"}).out, QString("hello\ncopy line\n"));
    QCOMPARE(run({"macro", "run", "copy line"}).code, 0);
    QCOMPARE(m_fake.calls.last(), QString("RunMacro copy line"));
    QCOMPARE(run({"macro", "stop"}).code, 0);
    QCOMPARE(m_fake.calls.last(), QString("StopMacros"));
    QCOMPARE(run({"record", "on"}).code, 0);
    QCOMPARE(m_fake.calls.last(), QString("SetRecording 1"));
    QCOMPARE(run({"reload"}).code, 0);
    QCOMPARE(m_fake.calls.last(), QString("Reload"));
}

void TestGkeyctl::lcd()
{
    registerFake();
    QCOMPARE(run({"lcd", "text", "-s", "5", "CPU 40%", "GPU 61°"}).code, 0);
    QCOMPARE(m_fake.calls.last(), QString("LcdText 5 [CPU 40%\nGPU 61°]"));
    QCOMPARE(run({"lcd", "page", "clock"}).code, 0);
    QCOMPARE(m_fake.calls.last(), QString("LcdPage clock"));
}

void TestGkeyctl::lcdStdin()
{
    registerFake();
    QCOMPARE(run({"lcd", "text", "-"}, "one\ntwo\n").code, 0);
    QCOMPARE(m_fake.calls.last(), QString("LcdText 0 [one\ntwo]"));
}

void TestGkeyctl::refused()
{
    registerFake();
    m_fake.answer = false;
    Result result = run({"macro", "run", "nope"});
    QCOMPARE(result.code, 1);
    QVERIFY(result.err.contains("no macro \"nope\""));
    result = run({"mode", "2"});
    QCOMPARE(result.code, 1);
}

void TestGkeyctl::usageError()
{
    const Result result = run({"mode", "7"});
    QCOMPARE(result.code, 2);
    QVERIFY2(result.err.contains("gkeyctl: mode:"), qPrintable(result.err));
    QCOMPARE(run({"--help"}).code, 0);
    QVERIFY(run({"--version"}).out.startsWith("gkeyctl "));
}

QTEST_GUILESS_MAIN(TestGkeyctl)
#include "tst_gkeyctl.moc"
