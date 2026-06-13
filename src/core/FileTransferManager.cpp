#include "FileTransferManager.h"

#include <QFile>
#include <QFileInfo>
#include <QTimer>
#include "StringUtils.h"
#include "ByteFormat.h"

namespace {
constexpr int kFileTransferChunkSize = 4096;
constexpr qint64 kFileTransferPendingLimit = 32 * 1024;


QString byteCount(qint64 bytes)
{
    QString text;
    ByteFormat::appendUnsignedNumber(text, bytes < 0 ? 0 : static_cast<quint64>(bytes));
    text += QLatin1String(" bytes");
    return text;
}
}

FileTransferManager::FileTransferManager(QObject *parent)
    : QObject(parent)
{
}

FileTransferManager::~FileTransferManager()
{
    closeFile();
}

void FileTransferManager::setPendingBytesCallback(void *context, PendingBytesCallback callback)
{
    m_pendingContext = context;
    m_pendingCallback = callback;
}

void FileTransferManager::setWriteCallback(void *context, WriteCallback callback)
{
    m_writeContext = context;
    m_writeCallback = callback;
}

void FileTransferManager::setProgressCallback(void *context, ProgressCallback callback)
{
    m_progressContext = context;
    m_progressCallback = callback;
}

void FileTransferManager::setFinishedCallback(void *context, TextCallback callback)
{
    m_finishedContext = context;
    m_finishedCallback = callback;
}

void FileTransferManager::setErrorCallback(void *context, TextCallback callback)
{
    m_errorContext = context;
    m_errorCallback = callback;
}

bool FileTransferManager::start(const QString &path, QString *error)
{
    if (m_active) {
        if (error) *error = latin1("A file transfer is already running");
        return false;
    }
    auto *file = new QFile(path, this);
    if (!file->open(QIODevice::ReadOnly)) {
        if (error) *error = file->errorString();
        file->deleteLater();
        return false;
    }
    const QFileInfo info(path);
    const qint64 totalBytes = info.size();
    if (totalBytes <= 0) {
        file->close();
        file->deleteLater();
        if (error) *error = latin1("Selected file is empty");
        return false;
    }

    m_file = file;
    m_fileName = info.fileName();
    m_queuedBytes = 0;
    m_totalBytes = totalBytes;
    m_active = true;
    notifyProgress();
    return true;
}

void FileTransferManager::cancel()
{
    if (!m_active) {
        return;
    }
    finish(latin1("File transfer stopped"));
}

void FileTransferManager::pump()
{
    if (!m_active || !m_file) {
        return;
    }
    if (m_pumping) {
        QTimer::singleShot(0, this, [this]() { pump(); });
        return;
    }
    m_pumping = true;
    while (m_active && m_file && !m_file->atEnd()) {
        const qint64 pending = pendingBytes();
        if (pending >= kFileTransferPendingLimit) {
            break;
        }
        const qint64 room = kFileTransferPendingLimit - pending;
        const QByteArray chunk = m_file->read(qMin<qint64>(kFileTransferChunkSize, room));
        if (chunk.isEmpty()) {
            const QString detail = m_file->errorString();
            m_pumping = false;
            fail(latin1("File transfer stopped: read failed"), detail);
            return;
        }
        QString writeError;
        const qint64 written = writeChunk(chunk, &writeError);
        if (written < 0) {
            m_pumping = false;
            fail(latin1("File transfer stopped: write failed"), writeError);
            return;
        }
        m_queuedBytes += chunk.size();
        notifyProgress();
    }
    if (m_active && m_file && m_file->atEnd()) {
        QString message = QLatin1String("File queued: ");
        message += byteCount(m_queuedBytes);
        finish(message);
    }
    m_pumping = false;
}

bool FileTransferManager::isActive() const
{
    return m_active;
}

qint64 FileTransferManager::queuedBytes() const
{
    return m_queuedBytes;
}

qint64 FileTransferManager::totalBytes() const
{
    return m_totalBytes;
}

QString FileTransferManager::fileName() const
{
    return m_fileName;
}

void FileTransferManager::finish(const QString &message)
{
    closeFile();
    m_active = false;
    m_pumping = false;
    m_queuedBytes = 0;
    m_totalBytes = 0;
    notifyProgress();
    if (m_finishedCallback) {
        m_finishedCallback(m_finishedContext, message);
    }
}

void FileTransferManager::fail(const QString &message, const QString &detail)
{
    finish(message);
    if (m_errorCallback) {
        m_errorCallback(m_errorContext, detail.isEmpty() ? message : detail);
    }
}

void FileTransferManager::closeFile()
{
    if (!m_file) {
        return;
    }
    if (m_file->isOpen()) {
        m_file->close();
    }
    m_file->deleteLater();
    m_file = nullptr;
    m_fileName.clear();
}

void FileTransferManager::notifyProgress()
{
    if (m_progressCallback) {
        m_progressCallback(m_progressContext, m_queuedBytes, m_totalBytes);
    }
}

qint64 FileTransferManager::pendingBytes() const
{
    return m_pendingCallback ? m_pendingCallback(m_pendingContext) : 0;
}

qint64 FileTransferManager::writeChunk(const QByteArray &chunk, QString *error)
{
    if (m_writeCallback) {
        return m_writeCallback(m_writeContext, chunk, error);
    }
    if (error) {
        *error = latin1("No serial writer is available");
    }
    return -1;
}
