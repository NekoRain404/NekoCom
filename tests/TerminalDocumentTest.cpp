#include "TerminalDocument.h"

#include <QtTest>

#include <QTextStream>

class TerminalDocumentTest : public QObject
{
    Q_OBJECT

private slots:
    void countsRxEntriesAndAcceptedTxBytes();
    void recordsAcceptedTxBytesWithoutVisibleEntry();
    void allHexUsesAcceptedTxBytesOnly();
    void reportsStoredTxWindowAvailability();
    void capsStoredAcceptedTxBytes();
    void exportsTextAndHex();
    void streamsTextLikePlainText();
    void writesSingleEntryLineLikeDocumentExport();
    void exportsEntriesOnSingleLines();
    void cachesVisibleEscapedEntryText();
    void matchesSearchByTextLevelAndHex();
    void matchesPreparedSearchQuery();
    void returnsRecentReceivedBytesWithoutTx();
    void tracksDroppedRxBytesForRecentWindowOffsets();
    void trimsVisibleEntriesWithoutResettingCounters();
    void trimsLargeOverflowInOnePass();
};

void TerminalDocumentTest::countsRxEntriesAndAcceptedTxBytes()
{
    TerminalDocument document;

    document.append(LogLevel::Info, QStringLiteral("ready"));
    document.append(LogLevel::Data, QStringLiteral("rx"), QByteArray("abc"));
    document.append(LogLevel::Tx, QStringLiteral("tx"), QByteArray("de"), true);
    document.recordTxBytes(QByteArray("de"));

    QCOMPARE(document.rxFrames(), 1);
    QCOMPARE(document.txFrames(), 1);
    QCOMPARE(document.rxBytes(), 3);
    QCOMPARE(document.txBytes(), 2);
    QCOMPARE(document.receivedBytes(), QByteArray("abc"));
}

void TerminalDocumentTest::recordsAcceptedTxBytesWithoutVisibleEntry()
{
    TerminalDocument document;

    document.append(LogLevel::Tx, QStringLiteral("queued"), {}, true);
    document.recordTxBytes(QByteArray("abc"));
    document.recordTxBytes(QByteArray("de"));

    QCOMPARE(document.entries().size(), 1);
    QCOMPARE(document.txFrames(), 2);
    QCOMPARE(document.txBytes(), 5);
    QCOMPARE(document.transmittedBytes(), QByteArray("abcde"));
    QCOMPARE(document.txHexText(), QStringLiteral("61 62 63 64 65"));
    QCOMPARE(document.hexText(false), QStringLiteral("61 62 63 64 65"));
}

void TerminalDocumentTest::allHexUsesAcceptedTxBytesOnly()
{
    TerminalDocument document;

    document.append(LogLevel::Data, QStringLiteral("rx"), QByteArray::fromHex("a55a"));
    document.append(LogLevel::Tx, QStringLiteral("requested"), QByteArray::fromHex("0102"), true);
    QCOMPARE(document.txBytes(), qint64(0));
    QCOMPARE(document.txFrames(), 0);
    QCOMPARE(document.txHexText(), QString());
    QCOMPARE(document.hexText(false), QStringLiteral("A5 5A"));

    document.recordTxBytes(QByteArray::fromHex("0102"));

    QCOMPARE(document.txBytes(), qint64(2));
    QCOMPARE(document.txFrames(), 1);
    QCOMPARE(document.hexText(true), QStringLiteral("A5 5A"));
    QCOMPARE(document.txHexText(), QStringLiteral("01 02"));
    QCOMPARE(document.hexText(false), QStringLiteral("A5 5A 01 02"));
}

void TerminalDocumentTest::reportsStoredTxWindowAvailability()
{
    TerminalDocument document;
    QVERIFY(!document.hasTransmittedBytes());

    document.recordTxBytes(QByteArray("x"));
    QVERIFY(document.hasTransmittedBytes());

    document.clear();
    QVERIFY(!document.hasTransmittedBytes());
}

void TerminalDocumentTest::capsStoredAcceptedTxBytes()
{
    TerminalDocument document;

    document.recordTxBytes(QByteArray(1024 * 1024 + 16, 'x'));

    QCOMPARE(document.txBytes(), qint64(1024 * 1024 + 16));
    QCOMPARE(document.transmittedBytes().size(), 1024 * 1024);
}

void TerminalDocumentTest::exportsTextAndHex()
{
    TerminalDocument document;

    document.append(LogLevel::Data, QStringLiteral("rx"), QByteArray::fromHex("a55a"));
    document.append(LogLevel::Tx, QStringLiteral("tx"), QByteArray::fromHex("0102"), true);
    document.recordTxBytes(QByteArray::fromHex("0102"));

    const QString textWithHex = document.plainText(true);
    QVERIFY(textWithHex.contains(QStringLiteral("[DATA] rx")));
    QVERIFY(textWithHex.contains(QStringLiteral("HEX=A5 5A")));
    QVERIFY(textWithHex.contains(QStringLiteral("[TX] tx")));
    QVERIFY(textWithHex.contains(QStringLiteral("HEX=01 02")));

    const QString textWithoutHex = document.plainText(false);
    QVERIFY(!textWithoutHex.contains(QStringLiteral("HEX=")));

    QCOMPARE(document.hexText(true), QStringLiteral("A5 5A"));
    QCOMPARE(document.hexText(false), QStringLiteral("A5 5A 01 02"));
}

void TerminalDocumentTest::streamsTextLikePlainText()
{
    TerminalDocument document;

    document.append(LogLevel::Data, QStringLiteral("rx\r\nline"), QByteArray::fromHex("a55a"));
    document.append(LogLevel::Tx, QStringLiteral("tx"), QByteArray::fromHex("0102"), true);

    QString streamed;
    QTextStream stream(&streamed);
    document.writeText(stream, true);

    QCOMPARE(streamed, document.plainText(true));
}

void TerminalDocumentTest::writesSingleEntryLineLikeDocumentExport()
{
    TerminalDocument document;
    const LogEntry &entry = document.append(LogLevel::Data, QStringLiteral("rx\r\nline"), QByteArray::fromHex("a55a"));

    QString line;
    QTextStream stream(&line);
    TerminalDocument::writeEntryLine(stream, entry, true);

    QCOMPARE(line, document.plainText(true));
    QVERIFY(line.contains(QStringLiteral("[DATA] rx\\r\\nline")));
    QVERIFY(line.contains(QStringLiteral("HEX=A5 5A")));
}

void TerminalDocumentTest::exportsEntriesOnSingleLines()
{
    TerminalDocument document;

    document.append(LogLevel::Data, QStringLiteral("line1\r\nline2"), QByteArray("line1\r\nline2"));

    const QString text = document.plainText(false);
    QVERIFY(text.contains(QStringLiteral("line1\\r\\nline2")));
    QCOMPARE(text.count(QLatin1Char('\n')), 1);
}

void TerminalDocumentTest::cachesVisibleEscapedEntryText()
{
    TerminalDocument document;
    document.append(LogLevel::Info, QStringLiteral("ready"));
    document.append(LogLevel::Data, QStringLiteral("line1\r\nline2"));

    QCOMPARE(document.entries().size(), 2);
    QVERIFY(document.entries().at(0).visibleText.isEmpty());
    QCOMPARE(document.entries().at(1).visibleText, QStringLiteral("line1\\r\\nline2"));
}

void TerminalDocumentTest::matchesSearchByTextLevelAndHex()
{
    TerminalDocument document;
    const LogEntry &entry = document.append(LogLevel::Data, QStringLiteral("rx frame"), QByteArray::fromHex("a55a0d0a"));

    QVERIFY(TerminalDocument::matchesSearch(entry, QStringLiteral("frame")));
    QVERIFY(TerminalDocument::matchesSearch(entry, QStringLiteral("data")));
    QVERIFY(TerminalDocument::matchesSearch(entry, QStringLiteral("A5 5A")));
    QVERIFY(TerminalDocument::matchesSearch(entry, QStringLiteral("A55A")));
    QVERIFY(TerminalDocument::matchesSearch(entry, QStringLiteral("0xA5,0x5A")));
    QVERIFY(TerminalDocument::matchesSearch(entry, QStringLiteral("0D 0A")));
    QVERIFY(!TerminalDocument::matchesSearch(entry, QStringLiteral("55")));
    QVERIFY(!TerminalDocument::matchesSearch(entry, QStringLiteral("missing")));

    const LogEntry &escapedEntry = document.append(LogLevel::Data, QStringLiteral("line1\r\nline2"));
    QVERIFY(TerminalDocument::matchesSearch(escapedEntry, QStringLiteral("\\r\\n")));
}

void TerminalDocumentTest::matchesPreparedSearchQuery()
{
    TerminalDocument document;
    const LogEntry &entry = document.append(LogLevel::Data, QStringLiteral("rx frame"), QByteArray::fromHex("a55a0d0a"));

    const TerminalDocument::SearchQuery textQuery = TerminalDocument::prepareSearch(QStringLiteral("  frame  "));
    QVERIFY(TerminalDocument::matchesSearch(entry, textQuery));

    const TerminalDocument::SearchQuery hexQuery = TerminalDocument::prepareSearch(QStringLiteral("\\xA5\\x5A"));
    QCOMPARE(hexQuery.hexBytes, QByteArray::fromHex("a55a"));
    QVERIFY(TerminalDocument::matchesSearch(entry, hexQuery));

    const TerminalDocument::SearchQuery missingQuery = TerminalDocument::prepareSearch(QStringLiteral("missing"));
    QVERIFY(!TerminalDocument::matchesSearch(entry, missingQuery));
}

void TerminalDocumentTest::returnsRecentReceivedBytesWithoutTx()
{
    TerminalDocument document;
    document.append(LogLevel::Data, QStringLiteral("rx1"), QByteArray("abc"));
    document.append(LogLevel::Tx, QStringLiteral("tx"), QByteArray("123"), true);
    document.append(LogLevel::Data, QStringLiteral("rx2"), QByteArray("defgh"));

    qint64 skipped = -1;
    QCOMPARE(document.recentReceivedBytes(4, &skipped), QByteArray("efgh"));
    QCOMPARE(skipped, qint64(4));
    QCOMPARE(document.recentReceivedBytes(32), QByteArray("abcdefgh"));
    QCOMPARE(document.recentReceivedBytes(0), QByteArray());
}

void TerminalDocumentTest::tracksDroppedRxBytesForRecentWindowOffsets()
{
    TerminalDocument document;
    document.setMaxEntries(200);

    for (int i = 0; i < 205; ++i) {
        document.append(LogLevel::Data, QStringLiteral("rx"), QByteArray("x"));
    }

    qint64 skipped = -1;
    QCOMPARE(document.droppedRxBytes(), qint64(5));
    QCOMPARE(document.recentReceivedBytes(4, &skipped), QByteArray("xxxx"));
    QCOMPARE(skipped, qint64(201));
    QCOMPARE(document.recentReceivedBytes(300).size(), 200);
}

void TerminalDocumentTest::trimsVisibleEntriesWithoutResettingCounters()
{
    TerminalDocument document;
    document.setMaxEntries(200);

    for (int i = 0; i < 205; ++i) {
        document.append(LogLevel::Data, QStringLiteral("rx %1").arg(i), QByteArray("x"));
    }

    QCOMPARE(document.entries().size(), 200);
    QCOMPARE(document.droppedEntries(), 5);
    QCOMPARE(document.rxFrames(), 205);
    QCOMPARE(document.rxBytes(), 205);
    QCOMPARE(document.entries().first().index, 6);
    QVERIFY(document.exportText().startsWith(QStringLiteral("# 5 older entries were trimmed")));
}

void TerminalDocumentTest::trimsLargeOverflowInOnePass()
{
    TerminalDocument document;
    document.setMaxEntries(500);

    for (int i = 0; i < 500; ++i) {
        document.append(LogLevel::Data, QStringLiteral("rx %1").arg(i), QByteArray("x"));
    }

    document.setMaxEntries(200);

    QCOMPARE(document.entries().size(), 200);
    QCOMPARE(document.droppedEntries(), 300);
    QCOMPARE(document.droppedRxBytes(), qint64(300));
    QCOMPARE(document.rxFrames(), 500);
    QCOMPARE(document.rxBytes(), qint64(500));
    QCOMPARE(document.entries().first().index, 301);
}

QTEST_MAIN(TerminalDocumentTest)
#include "TerminalDocumentTest.moc"
