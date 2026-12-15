// SPDX-FileCopyrightText: 2026 Lordbooker
// SPDX-License-Identifier: GPL-2.0-only

#include "StartModel.h"

#include <QTest>

class TestStartModel : public QObject {
    Q_OBJECT

private slots:
    void choose_data();
    void choose();
};

void TestStartModel::choose_data()
{
    QTest::addColumn<QString>("last");
    QTest::addColumn<QStringList>("order");
    QTest::addColumn<QStringList>("connected");
    QTest::addColumn<QString>("expected");

    const QStringList order{QStringLiteral("g11"), QStringLiteral("g13"), QStringLiteral("g15"),
                            QStringLiteral("g15v2"), QStringLiteral("g510")};
    QTest::newRow("last chosen, not connected")
        << QStringLiteral("g15") << order << QStringList{QStringLiteral("g13")} << QStringLiteral("g15");
    QTest::newRow("last chosen, nothing connected")
        << QStringLiteral("g510") << order << QStringList{} << QStringLiteral("g510");
    QTest::newRow("first start, one connected")
        << QString() << order << QStringList{QStringLiteral("g13")} << QStringLiteral("g13");
    QTest::newRow("first start, order of the selector, not of the daemon")
        << QString() << order << QStringList{QStringLiteral("g510"), QStringLiteral("g13")} << QStringLiteral("g13");
    QTest::newRow("first start, nothing connected") << QString() << order << QStringList{} << QStringLiteral("g11");
    QTest::newRow("last chosen model no longer known")
        << QStringLiteral("g99") << order << QStringList{QStringLiteral("g15v2")} << QStringLiteral("g15v2");
    QTest::newRow("connected model unknown")
        << QString() << order << QStringList{QStringLiteral("g99")} << QStringLiteral("g11");
    QTest::newRow("no models") << QString() << QStringList{} << QStringList{QStringLiteral("g13")} << QString();
}

void TestStartModel::choose()
{
    QFETCH(QString, last);
    QFETCH(QStringList, order);
    QFETCH(QStringList, connected);
    QFETCH(QString, expected);
    QCOMPARE(chooseStartModel(last, order, connected), expected);
}

QTEST_GUILESS_MAIN(TestStartModel)
#include "tst_startmodel.moc"
