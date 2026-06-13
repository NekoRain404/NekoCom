#include "FileSendFlow.h"

#include <QtTest>

class FileSendFlowTest : public QObject
{
    Q_OBJECT

private slots:
    void reportsNotOpenStatus();
    void classifiesRecoverableStartFailuresAsStatus();
    void classifiesReadFailureAsDialogAndLog();
    void formatsTxLogMessage();
};

void FileSendFlowTest::reportsNotOpenStatus()
{
    QCOMPARE(FileSendFlow::notOpenStatus(), QStringLiteral("Serial port is not open"));
}

void FileSendFlowTest::classifiesRecoverableStartFailuresAsStatus()
{
    FileSendFailureFeedback feedback = FileSendFlow::startFailure(QStringLiteral("/tmp/a.bin"),
                                                                  QStringLiteral("A file transfer is already running"));
    QCOMPARE(feedback.kind, FileSendFailureKind::Busy);
    QVERIFY(feedback.showStatus);
    QVERIFY(!feedback.showDialog);
    QVERIFY(!feedback.appendErrorLog);
    QCOMPARE(feedback.statusMessage, QStringLiteral("A file transfer is already running"));

    feedback = FileSendFlow::startFailure(QStringLiteral("/tmp/a.bin"), QStringLiteral("Selected file is empty"));
    QCOMPARE(feedback.kind, FileSendFailureKind::Empty);
    QVERIFY(feedback.showStatus);
    QCOMPARE(feedback.statusMessage, QStringLiteral("Selected file is empty"));
}

void FileSendFlowTest::classifiesReadFailureAsDialogAndLog()
{
    const FileSendFailureFeedback feedback = FileSendFlow::startFailure(QStringLiteral("/tmp/a.bin"),
                                                                       QStringLiteral("permission denied"));

    QCOMPARE(feedback.kind, FileSendFailureKind::ReadError);
    QVERIFY(!feedback.showStatus);
    QVERIFY(feedback.showDialog);
    QVERIFY(feedback.appendErrorLog);
    QCOMPARE(feedback.dialogTitle, QStringLiteral("NekoCom"));
    QCOMPARE(feedback.dialogMessage, QStringLiteral("Failed to read file:\n/tmp/a.bin\npermission denied"));
    QCOMPARE(feedback.errorLogMessage, QStringLiteral("File read failed: permission denied"));
}

void FileSendFlowTest::formatsTxLogMessage()
{
    QCOMPARE(FileSendFlow::txLogMessage(QStringLiteral("firmware.bin"), 4096),
             QStringLiteral("File: firmware.bin (4096 bytes)"));
    QCOMPARE(FileSendFlow::txLogMessage(QStringLiteral("bad.bin"), -1),
             QStringLiteral("File: bad.bin (0 bytes)"));
}

QTEST_MAIN(FileSendFlowTest)
#include "FileSendFlowTest.moc"
