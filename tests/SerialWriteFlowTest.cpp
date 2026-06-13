#include "SerialWriteFlow.h"

#include <QtTest>

class SerialWriteFlowTest : public QObject
{
    Q_OBJECT

private slots:
    void reportsNotOpenStatusWithoutAccepting();
    void reportsWriteFailureLogWithoutAccepting();
    void reportsAcceptedWriteActions();
};

void SerialWriteFlowTest::reportsNotOpenStatusWithoutAccepting()
{
    const SerialWriteFeedback feedback = SerialWriteFlow::notOpen();

    QCOMPARE(feedback.outcome, SerialWriteOutcome::NotOpen);
    QVERIFY(!feedback.accepted);
    QVERIFY(!feedback.updateStatus);
    QVERIFY(!feedback.appendTxLog);
    QCOMPARE(feedback.statusMessage, QStringLiteral("Serial port is not open"));
    QVERIFY(feedback.errorLogMessage.isEmpty());
}

void SerialWriteFlowTest::reportsWriteFailureLogWithoutAccepting()
{
    const SerialWriteFeedback feedback = SerialWriteFlow::failure(QStringLiteral("busy"));

    QCOMPARE(feedback.outcome, SerialWriteOutcome::Failed);
    QVERIFY(!feedback.accepted);
    QVERIFY(!feedback.updateStatus);
    QVERIFY(!feedback.appendTxLog);
    QVERIFY(feedback.statusMessage.isEmpty());
    QCOMPARE(feedback.errorLogMessage, QStringLiteral("Write failed: busy"));
}

void SerialWriteFlowTest::reportsAcceptedWriteActions()
{
    const SerialWriteFeedback feedback = SerialWriteFlow::accepted();

    QCOMPARE(feedback.outcome, SerialWriteOutcome::Accepted);
    QVERIFY(feedback.accepted);
    QVERIFY(feedback.updateStatus);
    QVERIFY(feedback.appendTxLog);
    QVERIFY(feedback.statusMessage.isEmpty());
    QVERIFY(feedback.errorLogMessage.isEmpty());
}

QTEST_MAIN(SerialWriteFlowTest)
#include "SerialWriteFlowTest.moc"
