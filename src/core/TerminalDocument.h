#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

class QTextStream;

enum class LogLevel {
    Info,
    Debug,
    Data,
    Warn,
    Error,
    Tx,
};

struct LogEntry {
    int index = 0;
    QString time;
    LogLevel level = LogLevel::Info;
    QString text;
    QString visibleText;
    QByteArray bytes;
    bool outbound = false;
};

class TerminalDocument
{
public:
    struct SearchQuery {
        QString text;
        QByteArray hexBytes;
    };

    const QList<LogEntry> &entries() const;
    const LogEntry &append(LogLevel level, const QString &text, const QByteArray &bytes = {}, bool outbound = false);
    void recordTxBytes(const QByteArray &bytes);
    void clear();

    void setMaxEntries(int maxEntries);
    int maxEntries() const;
    int droppedEntries() const;
    int rxFrames() const;
    int txFrames() const;
    qint64 rxBytes() const;
    qint64 txBytes() const;
    qint64 droppedRxBytes() const;
    bool hasTransmittedBytes() const;
    QByteArray receivedBytes() const;
    QByteArray transmittedBytes() const;
    QByteArray recentReceivedBytes(int limit, qint64 *skippedBytes = nullptr) const;
    void writeText(QTextStream &stream, bool includeHex = true) const;
    QString exportText() const;
    QString plainText(bool includeHex = true) const;
    QString txHexText() const;
    QString hexText(bool receivedOnly = false) const;
    static QString levelName(LogLevel level);
    static void writeEntryLine(QTextStream &stream, const LogEntry &entry, bool includeHex = true);
    static SearchQuery prepareSearch(const QString &search);
    static bool matchesSearch(const LogEntry &entry, const SearchQuery &query);
    static bool matchesSearch(const LogEntry &entry, const QString &search);

private:
    void trimToLimit();

    QList<LogEntry> m_entries;
    QByteArray m_transmittedBytes;
    qint64 m_rxBytes = 0;
    qint64 m_txBytes = 0;
    qint64 m_droppedRxBytes = 0;
    int m_rxFrames = 0;
    int m_txFrames = 0;
    int m_nextIndex = 1;
    int m_maxEntries = 5000;
    int m_droppedEntries = 0;
};
