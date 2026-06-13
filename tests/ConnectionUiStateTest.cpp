#include "ConnectionUiState.h"

#include <QtTest>

class ConnectionUiStateTest : public QObject
{
    Q_OBJECT

private slots:
    void buildsDisconnectedSessionRows();
    void locksNonCurrentRowsWhenConnected();
    void formatsConnectionStatus();
    void formatsConnectionLogMessagesAndEditability();
};

namespace {
Session makeSession(const QString &name, const QString &port, int baudRate)
{
    Session session;
    session.name = name;
    session.config.portName = port;
    session.config.baudRate = baudRate;
    return session;
}
}

void ConnectionUiStateTest::buildsDisconnectedSessionRows()
{
    SessionModel model;
    model.replaceAll({makeSession(QStringLiteral("First"), QString(), 9600),
                      makeSession(QStringLiteral("Second"), QStringLiteral("COM2"), 115200)}, 0);

    const QList<ConnectionSessionRow> rows = ConnectionUiState::sessionRows(model, false);
    QCOMPARE(rows.size(), 2);
    QCOMPARE(rows.at(0).name, QStringLiteral("First"));
    QCOMPARE(rows.at(0).port, QStringLiteral("No port selected"));
    QCOMPARE(rows.at(0).profile, QStringLiteral("9600  8-N-1"));
    QVERIFY(rows.at(0).current);
    QVERIFY(rows.at(0).enabled);
    QVERIFY(rows.at(1).enabled);
}

void ConnectionUiStateTest::locksNonCurrentRowsWhenConnected()
{
    SessionModel model;
    model.replaceAll({makeSession(QStringLiteral("First"), QStringLiteral("COM1"), 9600),
                      makeSession(QStringLiteral("Second"), QStringLiteral("COM2"), 115200)}, 1);

    const QList<ConnectionSessionRow> rows = ConnectionUiState::sessionRows(model, true);
    QCOMPARE(rows.size(), 2);
    QVERIFY(!rows.at(0).current);
    QVERIFY(!rows.at(0).enabled);
    QVERIFY(rows.at(1).current);
    QVERIFY(rows.at(1).enabled);
}

void ConnectionUiStateTest::formatsConnectionStatus()
{
    SessionModel model;
    model.replaceAll({makeSession(QStringLiteral("Device"), QStringLiteral("COM7"), 230400)}, 0);

    const ConnectionStatusText text = ConnectionUiState::statusText(model,
                                                                    true,
                                                                    true,
                                                                    QStringLiteral("COM7"),
                                                                    1536,
                                                                    2048,
                                                                    512,
                                                                    125);

    QCOMPARE(text.left, QStringLiteral("Connected / Paused COM7  230400  8-N-1"));
    QCOMPARE(text.right, QStringLiteral("RX: 1.5 KB    TX: 2.0 KB + 512 B queued    00:02:05"));
}

void ConnectionUiStateTest::formatsConnectionLogMessagesAndEditability()
{
    QVERIFY(ConnectionUiState::controlsEditable(false));
    QVERIFY(!ConnectionUiState::controlsEditable(true));
    QCOMPARE(ConnectionUiState::connectionLogMessage(true, QStringLiteral("COM9")),
             QStringLiteral("Port opened: COM9"));
    QCOMPARE(ConnectionUiState::connectionLogMessage(false, QStringLiteral("COM9")),
             QStringLiteral("Port closed: COM9"));
}

QTEST_MAIN(ConnectionUiStateTest)
#include "ConnectionUiStateTest.moc"
