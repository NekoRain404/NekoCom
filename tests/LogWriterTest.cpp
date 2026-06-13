#include "LogWriter.h"

#include <QtTest>

#include <QFile>
#include <QTemporaryDir>

class LogWriterTest : public QObject
{
    Q_OBJECT

private slots:
    void disabledWriterDoesNotCreateFile();
    void writesEntriesAndAcceptedTxChunks();
    void cachesFailedOpenUntilPathChanges();
};

namespace {
struct StatusProbe {
    int count = 0;
    QString message;
};

void captureStatus(void *context, const QString &message)
{
    auto *probe = static_cast<StatusProbe *>(context);
    ++probe->count;
    probe->message = message;
}

QString readAll(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }
    return QString::fromUtf8(file.readAll());
}
}

void LogWriterTest::disabledWriterDoesNotCreateFile()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("session.log"));

    LogWriter writer;
    writer.setPath(path);
    LogEntry entry;
    entry.level = LogLevel::Info;
    entry.text = QStringLiteral("ready");
    entry.visibleText = entry.text;
    writer.writeEntry(entry);
    writer.flush();

    QVERIFY(!QFile::exists(path));
}

void LogWriterTest::writesEntriesAndAcceptedTxChunks()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("session.log"));

    LogWriter writer;
    writer.setPath(path);
    writer.setEnabled(true);

    TerminalDocument document;
    const LogEntry &entry = document.append(LogLevel::Data,
                                            QStringLiteral("rx\r\nline"),
                                            QByteArray::fromHex("a55a"));
    writer.writeEntry(entry);
    writer.writeAcceptedTx(QByteArray::fromHex("01020a"));
    writer.flush();

    const QString text = readAll(path);
    QVERIFY(text.contains(QStringLiteral("[DATA] rx\\r\\nline    HEX=A5 5A")));
    QVERIFY(text.contains(QStringLiteral("[TX] accepted 3 bytes    HEX=01 02 0A")));
}

void LogWriterTest::cachesFailedOpenUntilPathChanges()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    LogWriter writer;
    StatusProbe probe;
    writer.setStatusCallback(&probe, captureStatus);
    writer.setEnabled(true);

    const QString blockedPath = dir.path();
    TerminalDocument document;
    const LogEntry &entry = document.append(LogLevel::Info, QStringLiteral("ready"));

    writer.setPath(blockedPath);
    writer.writeEntry(entry);
    writer.writeEntry(entry);
    QCOMPARE(probe.count, 1);
    QVERIFY(probe.message.contains(QStringLiteral("Log unavailable")));

    const QString workingPath = dir.filePath(QStringLiteral("ok.log"));
    writer.setPath(workingPath);
    writer.writeEntry(entry);
    writer.flush();
    QVERIFY(readAll(workingPath).contains(QStringLiteral("[INFO] ready")));
}

QTEST_MAIN(LogWriterTest)
#include "LogWriterTest.moc"
