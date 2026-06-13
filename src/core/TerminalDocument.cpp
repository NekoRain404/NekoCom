#include "TerminalDocument.h"

#include "ByteFormat.h"

#include <cstring>
#include <limits>
#include <QTextStream>
#include <QTime>
#include <QtGlobal>
#include "StringUtils.h"

namespace {
constexpr int kTransmittedBytesLimit = 1024 * 1024;

QString nowTime()
{
    return QTime::currentTime().toString(latin1("HH:mm:ss.zzz"));
}

bool needsVisibleEscaping(const QString &text)
{
    for (const QChar ch : text) {
        const ushort value = ch.unicode();
        if (value < 0x20 || value == 0x7f) {
            return true;
        }
    }
    return false;
}

const QString &entryVisibleText(const LogEntry &entry)
{
    return entry.visibleText.isEmpty() ? entry.text : entry.visibleText;
}

void appendPaddedIndex(QString &text, int index)
{
    const QString value = QString::number(index);
    for (int i = value.size(); i < 6; ++i) {
        text += QLatin1Char('0');
    }
    text += value;
}

void reserveHexText(QString &text, qint64 byteCount)
{
    if (byteCount <= 0) {
        return;
    }
    constexpr qint64 maxReserve = static_cast<qint64>(std::numeric_limits<int>::max());
    const qint64 reserveChars = byteCount > (maxReserve + 1) / 3 ? maxReserve : byteCount * 3 - 1;
    text.reserve(static_cast<int>(reserveChars));
}

}

const QList<LogEntry> &TerminalDocument::entries() const
{
    return m_entries;
}

const LogEntry &TerminalDocument::append(LogLevel level, const QString &text, const QByteArray &bytes, bool outbound)
{
    LogEntry entry;
    entry.index = m_nextIndex++;
    entry.time = nowTime();
    entry.level = level;
    entry.text = text;
    entry.bytes = bytes;
    entry.outbound = outbound;
    if (needsVisibleEscaping(text)) {
        entry.visibleText = ByteFormat::visibleString(text);
    }
    m_entries.append(entry);
    if (!bytes.isEmpty() && !outbound) {
        m_rxBytes += bytes.size();
        ++m_rxFrames;
    }
    trimToLimit();
    return m_entries.last();
}

void TerminalDocument::recordTxBytes(const QByteArray &bytes)
{
    if (bytes.isEmpty()) {
        return;
    }
    m_txBytes += bytes.size();
    ++m_txFrames;
    m_transmittedBytes.append(bytes);
    if (m_transmittedBytes.size() > kTransmittedBytesLimit) {
        m_transmittedBytes.remove(0, m_transmittedBytes.size() - kTransmittedBytesLimit);
    }
}

void TerminalDocument::clear()
{
    m_entries.clear();
    m_transmittedBytes.clear();
    m_rxBytes = 0;
    m_txBytes = 0;
    m_droppedRxBytes = 0;
    m_rxFrames = 0;
    m_txFrames = 0;
    m_nextIndex = 1;
    m_droppedEntries = 0;
}

void TerminalDocument::setMaxEntries(int maxEntries)
{
    m_maxEntries = qBound(200, maxEntries, 200000);
    trimToLimit();
}

int TerminalDocument::maxEntries() const
{
    return m_maxEntries;
}

int TerminalDocument::droppedEntries() const
{
    return m_droppedEntries;
}

int TerminalDocument::rxFrames() const
{
    return m_rxFrames;
}

int TerminalDocument::txFrames() const
{
    return m_txFrames;
}

qint64 TerminalDocument::rxBytes() const
{
    return m_rxBytes;
}

qint64 TerminalDocument::txBytes() const
{
    return m_txBytes;
}

qint64 TerminalDocument::droppedRxBytes() const
{
    return m_droppedRxBytes;
}

bool TerminalDocument::hasTransmittedBytes() const
{
    return !m_transmittedBytes.isEmpty();
}

QByteArray TerminalDocument::receivedBytes() const
{
    QByteArray data;
    for (const LogEntry &entry : m_entries) {
        if (!entry.outbound) {
            data.append(entry.bytes);
        }
    }
    return data;
}

QByteArray TerminalDocument::transmittedBytes() const
{
    return m_transmittedBytes;
}

QByteArray TerminalDocument::recentReceivedBytes(int limit, qint64 *skippedBytes) const
{
    const int boundedLimit = qMax(0, limit);
    const qint64 visibleRxBytes = qMax<qint64>(0, m_rxBytes - m_droppedRxBytes);
    if (skippedBytes) {
        *skippedBytes = m_droppedRxBytes + qMax<qint64>(0, visibleRxBytes - boundedLimit);
    }
    if (boundedLimit == 0 || visibleRxBytes == 0) {
        return {};
    }

    const int targetSize = static_cast<int>(qMin<qint64>(boundedLimit, visibleRxBytes));
    QByteArray data(targetSize, Qt::Uninitialized);
    int writeOffset = targetSize;
    for (auto it = m_entries.crbegin(); it != m_entries.crend() && writeOffset > 0; ++it) {
        if (it->outbound || it->bytes.isEmpty()) {
            continue;
        }
        const int take = qMin(writeOffset, it->bytes.size());
        writeOffset -= take;
        memcpy(data.data() + writeOffset, it->bytes.constData() + it->bytes.size() - take, take);
    }
    return data;
}

QString TerminalDocument::exportText() const
{
    return plainText(true);
}

void TerminalDocument::writeText(QTextStream &stream, bool includeHex) const
{
    if (m_droppedEntries > 0) {
        stream << latin1("# %1 older entries were trimmed from the in-memory view.\n").arg(m_droppedEntries);
    }
    for (const LogEntry &entry : m_entries) {
        writeEntryLine(stream, entry, includeHex);
    }
}

QString TerminalDocument::plainText(bool includeHex) const
{
    QString text;
    QTextStream stream(&text);
    writeText(stream, includeHex);
    return text;
}

QString TerminalDocument::txHexText() const
{
    QString text;
    reserveHexText(text, m_transmittedBytes.size());
    ByteFormat::appendHexText(text, m_transmittedBytes);
    return text;
}

QString TerminalDocument::hexText(bool receivedOnly) const
{
    const qint64 visibleRxBytes = qMax<qint64>(0, m_rxBytes - m_droppedRxBytes);
    const qint64 byteCount = visibleRxBytes + (receivedOnly ? 0 : m_transmittedBytes.size());
    QString text;
    reserveHexText(text, byteCount);
    for (const LogEntry &entry : m_entries) {
        if (!entry.bytes.isEmpty() && !entry.outbound) {
            ByteFormat::appendHexText(text, entry.bytes);
        }
    }
    if (!receivedOnly) {
        ByteFormat::appendHexText(text, m_transmittedBytes);
    }
    return text;
}

QString TerminalDocument::levelName(LogLevel level)
{
    switch (level) {
    case LogLevel::Info: return latin1("INFO");
    case LogLevel::Debug: return latin1("DEBUG");
    case LogLevel::Data: return latin1("DATA");
    case LogLevel::Warn: return latin1("WARN");
    case LogLevel::Error: return latin1("ERROR");
    case LogLevel::Tx: return latin1("TX");
    }
    return latin1("INFO");
}

void TerminalDocument::writeEntryLine(QTextStream &stream, const LogEntry &entry, bool includeHex)
{
    QString line;
    appendPaddedIndex(line, entry.index);
    line += QLatin1Char(' ');
    line += entry.time;
    line += QLatin1String(" [");
    line += TerminalDocument::levelName(entry.level);
    line += QLatin1String("] ");
    line += entryVisibleText(entry);
    if (includeHex && !entry.bytes.isEmpty()) {
        line += QLatin1String("    HEX=");
        line += ByteFormat::hexText(entry.bytes);
    }
    line += QLatin1Char('\n');
    stream << line;
}

TerminalDocument::SearchQuery TerminalDocument::prepareSearch(const QString &search)
{
    SearchQuery query;
    query.text = search.trimmed();
    if (!query.text.isEmpty()) {
        bool ok = false;
        query.hexBytes = ByteFormat::parseHexText(query.text, &ok);
        if (!ok) {
            query.hexBytes.clear();
        }
    }
    return query;
}

bool TerminalDocument::matchesSearch(const LogEntry &entry, const SearchQuery &query)
{
    if (query.text.isEmpty()) {
        return true;
    }
    if (entry.text.contains(query.text, Qt::CaseInsensitive)
        || (!entry.visibleText.isEmpty() && entry.visibleText.contains(query.text, Qt::CaseInsensitive))
        || TerminalDocument::levelName(entry.level).contains(query.text, Qt::CaseInsensitive)) {
        return true;
    }
    return !entry.bytes.isEmpty()
        && !query.hexBytes.isEmpty()
        && entry.bytes.indexOf(query.hexBytes) >= 0;
}

bool TerminalDocument::matchesSearch(const LogEntry &entry, const QString &search)
{
    return matchesSearch(entry, prepareSearch(search));
}

void TerminalDocument::trimToLimit()
{
    const int removeCount = m_entries.size() - m_maxEntries;
    if (removeCount <= 0) {
        return;
    }
    for (int i = 0; i < removeCount; ++i) {
        const LogEntry &entry = m_entries.at(i);
        if (!entry.outbound && !entry.bytes.isEmpty()) {
            m_droppedRxBytes += entry.bytes.size();
        }
    }
    m_entries.erase(m_entries.begin(), m_entries.begin() + removeCount);
    m_droppedEntries += removeCount;
}
