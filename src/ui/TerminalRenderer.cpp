#include "TerminalRenderer.h"

#include "ByteFormat.h"

#include <QtGlobal>
#include "StringUtils.h"

namespace {

void appendHexOffset(QString &text, qint64 value, int minimumWidth)
{
    ByteFormat::appendUnsignedNumber(text, value < 0 ? 0 : static_cast<quint64>(value), minimumWidth, 16);
}

void appendHexByte(QString &text, unsigned char byte)
{
    constexpr char digits[] = "0123456789ABCDEF";
    text += QLatin1Char(digits[byte >> 4]);
    text += QLatin1Char(digits[byte & 0x0f]);
}

void appendBinaryByte(QString &text, unsigned char byte)
{
    for (int bit = 7; bit >= 0; --bit) {
        text += QLatin1Char(byte & (1u << bit) ? '1' : '0');
    }
}

void appendEscapedHtml(QString &html, const QString &value)
{
    int firstEscaped = -1;
    for (int i = 0; i < value.size(); ++i) {
        const QChar ch = value.at(i);
        if (ch == QLatin1Char('&') || ch == QLatin1Char('<') || ch == QLatin1Char('>')) {
            firstEscaped = i;
            break;
        }
    }
    if (firstEscaped < 0) {
        html += value;
        return;
    }

    html.append(value.constData(), firstEscaped);
    for (int i = firstEscaped; i < value.size(); ++i) {
        const QChar ch = value.at(i);
        switch (ch.unicode()) {
        case '&':
            html += QLatin1String("&amp;");
            break;
        case '<':
            html += QLatin1String("&lt;");
            break;
        case '>':
            html += QLatin1String("&gt;");
            break;
        default:
            html += ch;
            break;
        }
    }
}

void appendInspectorNote(QString &text, int visibleBytes, qint64 skippedBytes)
{
    text += QLatin1String("# Showing last ");
    ByteFormat::appendDecimal(text, visibleBytes);
    text += QLatin1String(" bytes; ");
    ByteFormat::appendDecimal(text, skippedBytes);
    text += QLatin1String(" older RX bytes omitted\n");
}

const char *levelColor(LogLevel level)
{
    switch (level) {
    case LogLevel::Info: return "#6ee36f";
    case LogLevel::Debug: return "#54a8ff";
    case LogLevel::Data: return "#58d9e8";
    case LogLevel::Warn: return "#ffcc3d";
    case LogLevel::Error: return "#ff6b5d";
    case LogLevel::Tx: return "#d9b56f";
    }
    return "#d8dee9";
}
}

QString TerminalRenderer::terminalHtml(const TerminalDocument &document, const TerminalRenderOptions &options)
{
    const TerminalDocument::SearchQuery search = TerminalDocument::prepareSearch(options.searchText);
    const QString inboundColor = options.inboundColor.isEmpty() ? latin1("#d8dee9") : options.inboundColor;
    constexpr const char *outboundColor = "#d9b56f";
    QString html;
    html.reserve(qMin(document.entries().size() * 160, 1024 * 1024));
    html += QLatin1String("<pre>");
    for (const LogEntry &entry : document.entries()) {
        if (!levelVisible(entry.level, options)) {
            continue;
        }
        if (!TerminalDocument::matchesSearch(entry, search)) {
            continue;
        }

        const QString body = options.showHex && !entry.bytes.isEmpty()
            ? ByteFormat::hexText(entry.bytes)
            : (entry.visibleText.isEmpty() ? entry.text : entry.visibleText);
        html += QLatin1String("<span style='color:#74808d'>");
        ByteFormat::appendDecimal(html, entry.index, 6);
        html += QLatin1String("</span>  ");
        if (options.showTimestamp) {
            html += QLatin1String("<span style='color:#8b95a1'>");
            html += entry.time;
            html += QLatin1String("</span>  ");
        }
        html += QLatin1String("<span style='color:");
        html += QLatin1String(levelColor(entry.level));
        html += QLatin1String("'>[");
        html += TerminalDocument::levelName(entry.level);
        html += QLatin1String("]</span> <span style='color:");
        html += entry.outbound ? QLatin1String(outboundColor) : inboundColor;
        html += QLatin1String("'>");
        appendEscapedHtml(html, body);
        html += QLatin1String("</span>\n");
    }
    html += QLatin1String("</pre>");
    return html;
}

InspectorRenderResult TerminalRenderer::inspectorText(const TerminalDocument &document,
                                                      InspectorRenderPage page,
                                                      int byteLimit)
{
    InspectorRenderResult result;
    const bool renderHex = page == InspectorRenderPage::Hex;
    const bool renderBinary = page == InspectorRenderPage::Binary;
    const bool renderStructure = page == InspectorRenderPage::Structure;

    if (renderHex || renderBinary) {
        qint64 skipped = 0;
        const QByteArray data = document.recentReceivedBytes(byteLimit, &skipped);
        if (renderHex) {
            result.hex.reserve(data.size() * 5 + 128);
        }
        if (renderBinary) {
            result.binary.reserve(data.size() * 10 + 128);
        }
        if (skipped > 0) {
            if (renderHex) {
                appendInspectorNote(result.hex, data.size(), skipped);
            }
            if (renderBinary) {
                appendInspectorNote(result.binary, data.size(), skipped);
            }
        }
        for (int offset = 0; offset < data.size(); offset += 16) {
            const int lineSize = qMin(16, data.size() - offset);
            if (renderHex) {
                appendHexOffset(result.hex, skipped + offset, 8);
                result.hex += QLatin1String("   ");
                for (int i = 0; i < 16; ++i) {
                    if (i < lineSize) {
                        appendHexByte(result.hex, static_cast<unsigned char>(data.at(offset + i)));
                        result.hex += QLatin1Char(' ');
                    } else {
                        result.hex += QLatin1String("   ");
                    }
                }
                result.hex += QLatin1String("   ");
                for (int i = 0; i < lineSize; ++i) {
                    const auto ch = static_cast<unsigned char>(data.at(offset + i));
                    result.hex += (ch >= 32 && ch <= 126) ? QChar(ch) : QLatin1Char('.');
                }
                result.hex += QLatin1Char('\n');
            }
            if (renderBinary) {
                appendHexOffset(result.binary, skipped + offset, 8);
                result.binary += QLatin1String("   ");
                for (int i = 0; i < lineSize; ++i) {
                    appendBinaryByte(result.binary, static_cast<unsigned char>(data.at(offset + i)));
                    if (i + 1 < lineSize) {
                        result.binary += QLatin1Char(' ');
                    }
                }
                result.binary += QLatin1Char('\n');
            }
        }
    }
    if (renderStructure) {
        const auto &entries = document.entries();
        result.structure = QLatin1String("RX frames: ");
        ByteFormat::appendDecimal(result.structure, document.rxFrames());
        result.structure += QLatin1String("\nTX frames: ");
        ByteFormat::appendDecimal(result.structure, document.txFrames());
        result.structure += QLatin1String("\nRX bytes: ");
        result.structure += byteCount(document.rxBytes());
        result.structure += QLatin1String("\nTX bytes: ");
        result.structure += byteCount(document.txBytes());
        result.structure += QLatin1String("\nVisible entries: ");
        ByteFormat::appendDecimal(result.structure, entries.size());
        result.structure += QLatin1String(" / ");
        ByteFormat::appendDecimal(result.structure, document.maxEntries());
        result.structure += QLatin1String("\nTrimmed entries: ");
        ByteFormat::appendDecimal(result.structure, document.droppedEntries());
        result.structure += QLatin1String("\nLast level: ");
        result.structure += entries.isEmpty() ? latin1("-") : TerminalDocument::levelName(entries.last().level);
    }
    return result;
}

QString TerminalRenderer::byteCount(qint64 bytes)
{
    return ByteFormat::byteCount(bytes);
}

bool TerminalRenderer::levelVisible(LogLevel level, const TerminalRenderOptions &options)
{
    switch (level) {
    case LogLevel::Info: return options.showInfo;
    case LogLevel::Debug: return options.showDebug;
    case LogLevel::Data: return options.showData;
    case LogLevel::Warn: return options.showWarn;
    case LogLevel::Error: return options.showError;
    case LogLevel::Tx: return options.showTx;
    }
    return true;
}
