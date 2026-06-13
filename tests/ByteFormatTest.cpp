#include "ByteFormat.h"

#include <QtTest>

class ByteFormatTest : public QObject
{
    Q_OBJECT

private slots:
    void formatsByteCounts();
    void formatsHexWithSpacesAndUppercase();
    void appendsHexWithSingleSeparators();
    void parsesFlexibleHexText();
    void reportsInvalidHexText();
    void preservesPlainVisibleStrings();
    void makesControlCharactersVisibleInStrings();
    void preservesUtf8Text();
    void preservesValidReplacementCharacter();
    void makesControlBytesVisible();
    void fallsBackToHexForInvalidUtf8();
};

void ByteFormatTest::formatsByteCounts()
{
    QCOMPARE(ByteFormat::byteCount(0), QStringLiteral("0 B"));
    QCOMPARE(ByteFormat::byteCount(1536), QStringLiteral("1.5 KB"));
    QCOMPARE(ByteFormat::byteCount(5 * 1024 * 1024 + 128 * 1024), QStringLiteral("5.13 MB"));
}

void ByteFormatTest::formatsHexWithSpacesAndUppercase()
{
    QCOMPARE(ByteFormat::hexText(QByteArray::fromHex("00a55aff")), QStringLiteral("00 A5 5A FF"));
}

void ByteFormatTest::appendsHexWithSingleSeparators()
{
    QString text = QStringLiteral("A5");
    ByteFormat::appendHexText(text, QByteArray::fromHex("5a00"));
    QCOMPARE(text, QStringLiteral("A5 5A 00"));
}

void ByteFormatTest::parsesFlexibleHexText()
{
    bool ok = false;
    QString error;
    QCOMPARE(ByteFormat::parseHexText(QStringLiteral("0xA5, \\x5a-00"), &ok, &error), QByteArray::fromHex("a55a00"));
    QVERIFY(ok);
    QVERIFY(error.isEmpty());

    QCOMPARE(ByteFormat::parseHexText(QStringLiteral("\\x0d_0a"), &ok, &error), QByteArray("\r\n"));
    QVERIFY(ok);
    QVERIFY(error.isEmpty());
}

void ByteFormatTest::reportsInvalidHexText()
{
    bool ok = true;
    QString error;
    QVERIFY(ByteFormat::parseHexText(QStringLiteral("A"), &ok, &error).isEmpty());
    QVERIFY(!ok);
    QCOMPARE(error, QStringLiteral("Odd hex digits"));

    ok = true;
    error.clear();
    QVERIFY(ByteFormat::parseHexText(QStringLiteral("0x"), &ok, &error).isEmpty());
    QVERIFY(!ok);
    QCOMPARE(error, QStringLiteral("No hex bytes"));

    ok = true;
    error.clear();
    QVERIFY(ByteFormat::parseHexText(QStringLiteral("GG"), &ok, &error).isEmpty());
    QVERIFY(!ok);
    QCOMPARE(error, QStringLiteral("Invalid hex at 1"));

    ok = true;
    error.clear();
    QVERIFY(ByteFormat::parseHexText(QStringLiteral("G"), &ok, &error).isEmpty());
    QVERIFY(!ok);
    QCOMPARE(error, QStringLiteral("Odd hex digits"));

    ok = true;
    error.clear();
    QVERIFY(ByteFormat::parseHexText(QStringLiteral("A G"), &ok, &error).isEmpty());
    QVERIFY(!ok);
    QCOMPARE(error, QStringLiteral("Invalid hex at 2"));
}

void ByteFormatTest::preservesPlainVisibleStrings()
{
    QCOMPARE(ByteFormat::visibleString(QStringLiteral("status ok")), QStringLiteral("status ok"));
}

void ByteFormatTest::makesControlCharactersVisibleInStrings()
{
    QCOMPARE(ByteFormat::visibleString(QStringLiteral("A\r\nB")), QStringLiteral("A\\r\\nB"));
}

void ByteFormatTest::preservesUtf8Text()
{
    QCOMPARE(ByteFormat::visibleText(QStringLiteral("status ok").toUtf8()), QStringLiteral("status ok"));
}

void ByteFormatTest::preservesValidReplacementCharacter()
{
    QString expected;
    expected.append(QChar(QChar::ReplacementCharacter));
    QCOMPARE(ByteFormat::visibleText(QByteArray::fromHex("efbfbd")), expected);
}

void ByteFormatTest::makesControlBytesVisible()
{
    QCOMPARE(ByteFormat::visibleText(QByteArray("A\r\n\0B\x1b", 6)), QStringLiteral("A\\r\\n\\0B\\x1B"));
    QCOMPARE(ByteFormat::visibleText(QByteArray("A\x7f", 2)), QStringLiteral("A\\x7F"));
}

void ByteFormatTest::fallsBackToHexForInvalidUtf8()
{
    QCOMPARE(ByteFormat::visibleText(QByteArray::fromHex("fffefd")), QStringLiteral("FF FE FD"));
}

QTEST_MAIN(ByteFormatTest)
#include "ByteFormatTest.moc"
