#include "SendPayloadBuilder.h"

#include <QtTest>

class SendPayloadBuilderTest : public QObject
{
    Q_OBJECT

private slots:
    void mapsLineEndingSettingsAndIndexes();
    void buildsTextPayloadWithLineEndingAndLabel();
    void buildsLineEndingOnlyPayload();
    void buildsHexPayloadWithoutTextLineEnding();
    void rejectsInvalidHex();
    void rejectsOversizedTextBeforeEncoding();
};

void SendPayloadBuilderTest::mapsLineEndingSettingsAndIndexes()
{
    QCOMPARE(SendPayloadBuilder::lineEndingFromSetting(QStringLiteral("CRLF")), SendLineEnding::Crlf);
    QCOMPARE(SendPayloadBuilder::lineEndingFromSetting(QStringLiteral("CR")), SendLineEnding::Cr);
    QCOMPARE(SendPayloadBuilder::lineEndingFromSetting(QStringLiteral("LF")), SendLineEnding::Lf);
    QCOMPARE(SendPayloadBuilder::lineEndingFromSetting(QStringLiteral("None")), SendLineEnding::None);
    QCOMPARE(SendPayloadBuilder::lineEndingIndex(SendLineEnding::Cr), 2);
    QCOMPARE(SendPayloadBuilder::lineEndingFromIndex(3), SendLineEnding::None);
    QCOMPARE(SendPayloadBuilder::lineEndingLabel(SendLineEnding::Lf), QStringLiteral("LF (\\n)"));
}

void SendPayloadBuilderTest::buildsTextPayloadWithLineEndingAndLabel()
{
    SendPayloadRequest request;
    request.raw = QStringLiteral(" AT ");
    request.mode = SendInputMode::Text;
    request.lineEnding = SendLineEnding::Crlf;

    const SendPayloadResult result = SendPayloadBuilder::build(request);

    QVERIFY(result.ok);
    QCOMPARE(result.payload, QByteArray(" AT \r\n"));
    QCOMPARE(result.label, QStringLiteral(" AT "));
    QCOMPARE(result.displayText, QStringLiteral("6 B"));
}

void SendPayloadBuilderTest::buildsLineEndingOnlyPayload()
{
    SendPayloadRequest request;
    request.mode = SendInputMode::Text;
    request.lineEnding = SendLineEnding::Cr;

    const SendPayloadResult result = SendPayloadBuilder::build(request);

    QVERIFY(result.ok);
    QCOMPARE(result.payload, QByteArray("\r", 1));
    QCOMPARE(result.label, QStringLiteral("CR (\\r)"));
    QCOMPARE(result.displayText, QStringLiteral("1 B"));
}

void SendPayloadBuilderTest::buildsHexPayloadWithoutTextLineEnding()
{
    SendPayloadRequest request;
    request.raw = QStringLiteral("0xA5, \\x5a-00");
    request.mode = SendInputMode::Hex;
    request.lineEnding = SendLineEnding::Crlf;

    const SendPayloadResult result = SendPayloadBuilder::build(request);

    QVERIFY(result.ok);
    QCOMPARE(result.payload, QByteArray::fromHex("a55a00"));
    QCOMPARE(result.label, QStringLiteral("0xA5, \\x5a-00"));
    QCOMPARE(result.displayText, QStringLiteral("3 B"));
}

void SendPayloadBuilderTest::rejectsInvalidHex()
{
    SendPayloadRequest request;
    request.raw = QStringLiteral("A");
    request.mode = SendInputMode::Hex;

    const SendPayloadResult result = SendPayloadBuilder::build(request);

    QVERIFY(!result.ok);
    QCOMPARE(result.error, QStringLiteral("Odd hex digits"));
    QCOMPARE(result.displayText, result.error);
    QVERIFY(result.payload.isEmpty());
}

void SendPayloadBuilderTest::rejectsOversizedTextBeforeEncoding()
{
    SendPayloadRequest request;
    request.raw = QStringLiteral("ABCD");
    request.mode = SendInputMode::Text;
    request.lineEnding = SendLineEnding::Crlf;
    request.maxBytes = 5;

    const SendPayloadResult result = SendPayloadBuilder::build(request);

    QVERIFY(!result.ok);
    QCOMPARE(result.error, QStringLiteral("Payload exceeds 1 MiB"));
    QVERIFY(result.payload.isEmpty());
}

QTEST_MAIN(SendPayloadBuilderTest)
#include "SendPayloadBuilderTest.moc"
