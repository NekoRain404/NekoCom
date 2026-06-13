#include "FileTransferManager.h"

#include <QtTest>

#include <QFile>
#include <QTemporaryDir>

class FileTransferManagerTest : public QObject
{
    Q_OBJECT

private slots:
    void rejectsMissingAndEmptyFiles();
    void queuesFileInChunksAndReportsProgress();
    void honorsPendingWindowUntilPumpedAgain();
    void cancelReportsStopped();
};

namespace {
struct Probe {
    QByteArray written;
    QList<qint64> progress;
    QString finished;
    QString error;
    qint64 pending = 0;
};

qint64 pendingBytes(void *context)
{
    return static_cast<Probe *>(context)->pending;
}

qint64 writeChunk(void *context, const QByteArray &chunk, QString *error)
{
    Q_UNUSED(error);
    auto *probe = static_cast<Probe *>(context);
    probe->written += chunk;
    probe->pending += chunk.size();
    return chunk.size();
}

void recordProgress(void *context, qint64 queued, qint64 total)
{
    auto *probe = static_cast<Probe *>(context);
    probe->progress.append(queued);
    probe->progress.append(total);
}

void recordFinished(void *context, const QString &message)
{
    static_cast<Probe *>(context)->finished = message;
}

void recordError(void *context, const QString &message)
{
    static_cast<Probe *>(context)->error = message;
}

QString writeTempFile(QTemporaryDir &dir, const QByteArray &data)
{
    const QString path = dir.filePath(QStringLiteral("payload.bin"));
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return {};
    }
    file.write(data);
    return path;
}

void wire(FileTransferManager &manager, Probe &probe)
{
    manager.setPendingBytesCallback(&probe, pendingBytes);
    manager.setWriteCallback(&probe, writeChunk);
    manager.setProgressCallback(&probe, recordProgress);
    manager.setFinishedCallback(&probe, recordFinished);
    manager.setErrorCallback(&probe, recordError);
}
}

void FileTransferManagerTest::rejectsMissingAndEmptyFiles()
{
    FileTransferManager manager;
    QString error;
    QVERIFY(!manager.start(QStringLiteral("/tmp/nekocom-missing-file.bin"), &error));
    QVERIFY(!error.isEmpty());

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString emptyPath = writeTempFile(dir, {});
    QVERIFY(!emptyPath.isEmpty());
    QVERIFY(!manager.start(emptyPath, &error));
    QCOMPARE(error, QStringLiteral("Selected file is empty"));
}

void FileTransferManagerTest::queuesFileInChunksAndReportsProgress()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QByteArray payload(9000, 'a');
    const QString path = writeTempFile(dir, payload);
    QVERIFY(!path.isEmpty());

    FileTransferManager manager;
    Probe probe;
    wire(manager, probe);
    QVERIFY(manager.start(path));
    QVERIFY(manager.isActive());
    manager.pump();

    QCOMPARE(probe.written, payload);
    QVERIFY(!manager.isActive());
    QVERIFY(probe.finished.contains(QStringLiteral("File queued")));
    QVERIFY(probe.progress.contains(qint64(9000)));
}

void FileTransferManagerTest::honorsPendingWindowUntilPumpedAgain()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QByteArray payload(40000, 'b');
    const QString path = writeTempFile(dir, payload);
    QVERIFY(!path.isEmpty());

    FileTransferManager manager;
    Probe probe;
    wire(manager, probe);
    QVERIFY(manager.start(path));
    manager.pump();
    QVERIFY(manager.isActive());
    QVERIFY(probe.written.size() < payload.size());

    probe.pending = 0;
    manager.pump();
    QCOMPARE(probe.written, payload);
    QVERIFY(!manager.isActive());
}

void FileTransferManagerTest::cancelReportsStopped()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QByteArray payload(40000, 'c');
    const QString path = writeTempFile(dir, payload);
    QVERIFY(!path.isEmpty());

    FileTransferManager manager;
    Probe probe;
    probe.pending = 32 * 1024;
    wire(manager, probe);
    QVERIFY(manager.start(path));
    QVERIFY(manager.isActive());

    manager.cancel();
    QVERIFY(!manager.isActive());
    QCOMPARE(probe.finished, QStringLiteral("File transfer stopped"));
}

QTEST_MAIN(FileTransferManagerTest)
#include "FileTransferManagerTest.moc"
