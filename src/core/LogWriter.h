#pragma once

#include "TerminalDocument.h"

#include <QFile>
#include <QObject>
#include <QTimer>

class LogWriter : public QObject
{
public:
    using TextCallback = void (*)(void *context, const QString &message);

    explicit LogWriter(QObject *parent = nullptr);
    ~LogWriter() override;

    void setStatusCallback(void *context, TextCallback callback);
    void setEnabled(bool enabled);
    bool isEnabled() const;
    void setPath(const QString &path);
    QString path() const;
    void clearFailure();

    void writeEntry(const LogEntry &entry);
    void writeAcceptedTx(const QByteArray &bytes);
    void flush();
    void close();

private:
    QFile *ensureFile();
    void scheduleFlush();
    void notifyStatus(const QString &message);

    QFile m_file;
    QTimer m_flushTimer;
    void *m_statusContext = nullptr;
    TextCallback m_statusCallback = nullptr;
    QString m_path;
    QString m_filePath;
    QString m_failurePath;
    bool m_enabled = false;
};
