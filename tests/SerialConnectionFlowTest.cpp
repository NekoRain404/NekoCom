#include "SerialConnectionFlow.h"

#include <QtTest>

class SerialConnectionFlowTest : public QObject
{
    Q_OBJECT

private slots:
    void rejectsMissingPort();
    void rejectsInvalidBaudRate();
    void acceptsValidOpenRequest();
    void formatsOpenFailure();
    void returnsRefreshPortStatus();
};

void SerialConnectionFlowTest::rejectsMissingPort()
{
    SerialConfig config;
    config.portName.clear();

    const SerialOpenCheck check = SerialConnectionFlow::validateOpenRequest(config);
    QVERIFY(!check.ok);
    QCOMPARE(check.warningTitle, QStringLiteral("NekoCom"));
    QCOMPARE(check.warningMessage, QStringLiteral("Please select or enter a serial port first."));
    QCOMPARE(check.logMessage, QStringLiteral("Open skipped: no serial port selected"));
}

void SerialConnectionFlowTest::rejectsInvalidBaudRate()
{
    SerialConfig config;
    config.portName = QStringLiteral("/dev/ttyUSB0");
    config.baudRate = 0;

    const SerialOpenCheck check = SerialConnectionFlow::validateOpenRequest(config);
    QVERIFY(!check.ok);
    QCOMPARE(check.warningMessage, QStringLiteral("Please enter a valid baud rate."));
    QCOMPARE(check.logMessage, QStringLiteral("Open skipped: invalid baud rate"));
}

void SerialConnectionFlowTest::acceptsValidOpenRequest()
{
    SerialConfig config;
    config.portName = QStringLiteral("/dev/ttyUSB0");
    config.baudRate = 115200;

    const SerialOpenCheck check = SerialConnectionFlow::validateOpenRequest(config);
    QVERIFY(check.ok);
    QVERIFY(check.warningMessage.isEmpty());
    QVERIFY(check.logMessage.isEmpty());
}

void SerialConnectionFlowTest::formatsOpenFailure()
{
    const SerialOpenCheck check = SerialConnectionFlow::openFailure(QStringLiteral("/dev/ttyUSB0"),
                                                                    QStringLiteral("Permission denied"));

    QVERIFY(!check.ok);
    QCOMPARE(check.warningTitle, QStringLiteral("NekoCom"));
    QCOMPARE(check.warningMessage, QStringLiteral("Failed to open /dev/ttyUSB0:\nPermission denied"));
    QCOMPARE(check.logMessage, QStringLiteral("Open failed: Permission denied"));
}

void SerialConnectionFlowTest::returnsRefreshPortStatus()
{
    QCOMPARE(SerialConnectionFlow::refreshPortsStatus(true), QStringLiteral("Serial ports refreshed"));
    QCOMPARE(SerialConnectionFlow::refreshPortsStatus(false), QStringLiteral("No serial ports detected; enter a port manually"));
}

QTEST_MAIN(SerialConnectionFlowTest)
#include "SerialConnectionFlowTest.moc"
