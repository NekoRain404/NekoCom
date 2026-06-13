#pragma once

#include <QByteArray>
#include <QObject>
#include <QString>

class QFile;

class FileTransferManager : public QObject
{
public:
    using PendingBytesCallback = qint64 (*)(void *context);
    using WriteCallback = qint64 (*)(void *context, const QByteArray &chunk, QString *error);
    using ProgressCallback = void (*)(void *context, qint64 queuedBytes, qint64 totalBytes);
    using TextCallback = void (*)(void *context, const QString &message);

    explicit FileTransferManager(QObject *parent = nullptr);
    ~FileTransferManager() override;

    void setPendingBytesCallback(void *context, PendingBytesCallback callback);
    void setWriteCallback(void *context, WriteCallback callback);
    void setProgressCallback(void *context, ProgressCallback callback);
    void setFinishedCallback(void *context, TextCallback callback);
    void setErrorCallback(void *context, TextCallback callback);

    bool start(const QString &path, QString *error = nullptr);
    void cancel();
    void pump();
    bool isActive() const;
    qint64 queuedBytes() const;
    qint64 totalBytes() const;
    QString fileName() const;

private:
    void finish(const QString &message);
    void fail(const QString &message, const QString &detail);
    void closeFile();
    void notifyProgress();
    qint64 pendingBytes() const;
    qint64 writeChunk(const QByteArray &chunk, QString *error);

    QFile *m_file = nullptr;
    void *m_pendingContext = nullptr;
    PendingBytesCallback m_pendingCallback = nullptr;
    void *m_writeContext = nullptr;
    WriteCallback m_writeCallback = nullptr;
    void *m_progressContext = nullptr;
    ProgressCallback m_progressCallback = nullptr;
    void *m_finishedContext = nullptr;
    TextCallback m_finishedCallback = nullptr;
    void *m_errorContext = nullptr;
    TextCallback m_errorCallback = nullptr;
    QString m_fileName;
    qint64 m_queuedBytes = 0;
    qint64 m_totalBytes = 0;
    bool m_active = false;
    bool m_pumping = false;
};
