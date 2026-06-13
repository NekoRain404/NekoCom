#include "SessionActionFlow.h"

#include <QtTest>

class SessionActionFlowTest : public QObject
{
    Q_OBJECT

private slots:
    void allowsSessionActionsWhenDisconnected();
    void blocksSessionActionsWhenConnected();
    void guardsSessionSwitchingOnlyWhenChangingRows();
    void returnsSuccessMessages();
    void returnsDeleteBlockedMessage();
};

void SessionActionFlowTest::allowsSessionActionsWhenDisconnected()
{
    const SessionAction actions[] = {
        SessionAction::Create,
        SessionAction::Duplicate,
        SessionAction::Rename,
        SessionAction::Delete,
        SessionAction::Switch,
    };
    for (SessionAction action : actions) {
        const SessionActionCheck check = SessionActionFlow::canStart(action, false);
        QVERIFY(check.allowed);
        QVERIFY(check.statusMessage.isEmpty());
    }
}

void SessionActionFlowTest::blocksSessionActionsWhenConnected()
{
    const SessionAction actions[] = {
        SessionAction::Create,
        SessionAction::Duplicate,
        SessionAction::Rename,
        SessionAction::Delete,
    };
    for (SessionAction action : actions) {
        const SessionActionCheck check = SessionActionFlow::canStart(action, true);
        QVERIFY(!check.allowed);
        QCOMPARE(check.statusMessage, QStringLiteral("Disconnect before changing sessions"));
    }
}

void SessionActionFlowTest::guardsSessionSwitchingOnlyWhenChangingRows()
{
    SessionActionCheck check = SessionActionFlow::canSwitch(false, 2, 0);
    QVERIFY(check.allowed);
    QVERIFY(check.statusMessage.isEmpty());

    check = SessionActionFlow::canSwitch(true, 1, 1);
    QVERIFY(check.allowed);
    QVERIFY(check.statusMessage.isEmpty());

    check = SessionActionFlow::canSwitch(true, 2, 1);
    QVERIFY(!check.allowed);
    QCOMPARE(check.statusMessage, QStringLiteral("Disconnect before switching sessions"));
}

void SessionActionFlowTest::returnsSuccessMessages()
{
    QCOMPARE(SessionActionFlow::successMessage(SessionAction::Create),
             QStringLiteral("Created a new session profile"));
    QCOMPARE(SessionActionFlow::successMessage(SessionAction::Duplicate),
             QStringLiteral("Session duplicated"));
    QCOMPARE(SessionActionFlow::successMessage(SessionAction::Rename),
             QStringLiteral("Session renamed"));
    QCOMPARE(SessionActionFlow::successMessage(SessionAction::Delete, QStringLiteral("Bench")),
             QStringLiteral("Deleted Bench"));
    QCOMPARE(SessionActionFlow::successMessage(SessionAction::Switch, QStringLiteral("Bench")),
             QStringLiteral("Switched to Bench"));
}

void SessionActionFlowTest::returnsDeleteBlockedMessage()
{
    QCOMPARE(SessionActionFlow::deleteBlockedMessage(), QStringLiteral("Keep at least one session"));
}

QTEST_MAIN(SessionActionFlowTest)
#include "SessionActionFlowTest.moc"
