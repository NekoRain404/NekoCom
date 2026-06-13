#include "LogWriter.h"

#include "ByteFormat.h"

#include <QDir>
#include <QFileInfo>
#include <QTextStream>
#include <QTime>
#include "StringUtils.h"

namespace {
constexpr int kLogFlushIntervalMs = 250;
}

LogWriter::LogWriter(QObject *parent)
    : QObject(parent)
{
    m_flushTimer.setSingleShot(true);
    connect(&m_flushTimer, &QTimer::timeout, this, &LogWriter::flush);
}

LogWriter::~LogWriter()
{
    close();
}

void LogWriter::setStatusCallback(void *context, TextCallback callback)
{
    m_statusContext = context;
    m_statusCallback = callback;
}

void LogWriter::setEnabled(bool enabled)
{
    if (m_enabled == enabled) {
        return;
    }
    m_enabled = enabled;
    if (!enabled) {
        close();
    }
}

bool LogWriter::isEnabled() const
{
    return m_enabled;
}

void LogWriter::setPath(const QString &path)
{
    if (m_path == path) {
        return;
    }
    m_path = path;
    m_failurePath.clear();
    close();
}

QString LogWriter::path() const
{
    return m_path;
}

void LogWriter::clearFailure()
{
    m_failurePath.clear();
}

void LogWriter::writeEntry(const LogEntry &entry)
{
    QFile *file = ensureFile();
    if (!file) {
        return;
    }
    QTextStream stream(file);
    TerminalDocument::writeEntryLine(stream, entry, true);
    scheduleFlush();
}

void LogWriter::writeAcceptedTx(const QByteArray &bytes)
{
    if (bytes.isEmpty()) {
        return;
    }
    QFile *file = ensureFile();
    if (!file) {
        return;
    }
    QTextStream stream(file);
    QString line = QLatin1String("------ ");
    line += QTime::currentTime().toString(latin1("HH:mm:ss.zzz"));
    line += QLatin1String(" [TX] accepted ");
    ByteFormat::appendDecimal(line, bytes.size());
    line += QLatin1String(" bytes    HEX=");
    line += ByteFormat::hexText(bytes);
    line += QLatin1Char('\n');
    stream << line;
    scheduleFlush();
}

void LogWriter::flush()
{
    if (m_file.isOpen()) {
        m_file.flush();
    }
}

void LogWriter::close()
{
    m_flushTimer.stop();
    if (m_file.isOpen()) {
        m_file.flush();
        m_file.close();
    }
    m_file.setFileName(QString());
    m_filePath.clear();
}

QFile *LogWriter::ensureFile()
{
    if (!m_enabled || m_path.trimmed().isEmpty()) {
        return nullptr;
    }

    const QFileInfo info(m_path);
    const QString filePath = info.filePath();
    if (m_file.isOpen() && m_filePath == filePath) {
        return &m_file;
    }
    if (m_file.isOpen() || !m_filePath.isEmpty()) {
        close();
    }
    if (m_failurePath == filePath) {
        return nullptr;
    }

    QDir().mkpath(info.absolutePath());
    m_file.setFileName(filePath);
    if (!m_file.open(QIODevice::Append | QIODevice::Text)) {
        const QString error = m_file.errorString();
        m_file.setFileName(QString());
        m_filePath.clear();
        m_failurePath = filePath;
        notifyStatus(QString::fromLatin1("Log unavailable: ") + error);
        return nullptr;
    }
    m_failurePath.clear();
    m_filePath = filePath;
    return &m_file;
}

void LogWriter::scheduleFlush()
{
    if (!m_flushTimer.isActive()) {
        m_flushTimer.start(kLogFlushIntervalMs);
    }
}

void LogWriter::notifyStatus(const QString &message)
{
    if (m_statusCallback) {
        m_statusCallback(m_statusContext, message);
    }
}
