#include "ByteFormat.h"

#include <limits>
#include <QChar>
#include <QTextCodec>
#include "StringUtils.h"

namespace ByteFormat {

void appendUnsignedNumber(QString &text, quint64 value, int minimumWidth, int base)
{
    constexpr char digits[] = "0123456789ABCDEF";
    char buffer[64];
    int pos = static_cast<int>(sizeof(buffer));
    do {
        buffer[--pos] = digits[value % base];
        value /= base;
    } while (value > 0);
    while (static_cast<int>(sizeof(buffer)) - pos < minimumWidth) {
        buffer[--pos] = '0';
    }
    text += QLatin1String(buffer + pos, static_cast<int>(sizeof(buffer)) - pos);
}

void appendDecimal(QString &text, qint64 value, int minimumWidth)
{
    if (value < 0) {
        text += QLatin1Char('-');
        const quint64 magnitude = static_cast<quint64>(-(value + 1)) + 1;
        appendUnsignedNumber(text, magnitude, minimumWidth, 10);
        return;
    }
    appendUnsignedNumber(text, static_cast<quint64>(value), minimumWidth, 10);
}

namespace {
constexpr char kHexDigits[] = "0123456789ABCDEF";

void reserveHexText(QString &text, qint64 byteCount)
{
    if (byteCount <= 0) {
        return;
    }
    constexpr qint64 maxReserve = static_cast<qint64>(std::numeric_limits<int>::max());
    const qint64 reserveChars = byteCount > (maxReserve + 1) / 3 ? maxReserve : byteCount * 3 - 1;
    text.reserve(static_cast<int>(reserveChars));
}

bool isHexPrefix(const QString &value, int index)
{
    if (index + 1 >= value.size()) {
        return false;
    }
    const QChar first = value.at(index);
    const QChar second = value.at(index + 1).toLower();
    return (first == QLatin1Char('0') && second == QLatin1Char('x'))
        || (first == QLatin1Char('\\') && second == QLatin1Char('x'));
}

bool isHexSeparator(QChar ch)
{
    switch (ch.unicode()) {
    case ' ':
    case '\n':
    case '\r':
    case '\t':
    case ',':
    case ';':
    case ':':
    case '-':
    case '_':
        return true;
    default:
        return false;
    }
}

int hexValue(QChar ch)
{
    const ushort value = ch.unicode();
    if (value >= '0' && value <= '9') {
        return value - '0';
    }
    if (value >= 'A' && value <= 'F') {
        return 10 + value - 'A';
    }
    if (value >= 'a' && value <= 'f') {
        return 10 + value - 'a';
    }
    return -1;
}

bool needsVisibleEscape(QChar ch)
{
    const ushort value = ch.unicode();
    return value < 0x20 || value == 0x7f;
}

void appendVisibleChar(QString &text, QChar ch)
{
    switch (ch.unicode()) {
    case 0x00:
        text += QLatin1String("\\0");
        break;
    case 0x08:
        text += QLatin1String("\\b");
        break;
    case 0x09:
        text += QLatin1String("\\t");
        break;
    case 0x0a:
        text += QLatin1String("\\n");
        break;
    case 0x0c:
        text += QLatin1String("\\f");
        break;
    case 0x0d:
        text += QLatin1String("\\r");
        break;
    case 0x7f:
        text += QLatin1String("\\x7F");
        break;
    default:
        text += QLatin1String("\\x");
        text += QLatin1Char(kHexDigits[(ch.unicode() >> 4) & 0x0f]);
        text += QLatin1Char(kHexDigits[ch.unicode() & 0x0f]);
        break;
    }
}

struct AsciiScan {
    bool isAscii = true;
    int firstEscaped = -1;
};

AsciiScan scanAsciiBytes(const QByteArray &bytes)
{
    AsciiScan scan;
    for (int i = 0; i < bytes.size(); ++i) {
        const auto byte = static_cast<unsigned char>(bytes.at(i));
        if (byte >= 0x80) {
            scan.isAscii = false;
            return scan;
        }
        if (scan.firstEscaped < 0 && (byte < 0x20 || byte == 0x7f)) {
            scan.firstEscaped = i;
        }
    }
    return scan;
}

QString visibleAsciiText(const QByteArray &bytes, int firstEscaped)
{
    if (firstEscaped < 0) {
        return QString::fromLatin1(bytes);
    }

    QString text;
    text.reserve(bytes.size() + 8);
    text.append(QString::fromLatin1(bytes.constData(), firstEscaped));
    for (int i = firstEscaped; i < bytes.size(); ++i) {
        const auto byte = static_cast<unsigned char>(bytes.at(i));
        if (byte < 0x20 || byte == 0x7f) {
            appendVisibleChar(text, QChar(byte));
        } else {
            text += QLatin1Char(static_cast<char>(byte));
        }
    }
    return text;
}

}

QString byteCount(qint64 bytes)
{
    QString text;
    if (bytes < 1024) {
        appendDecimal(text, bytes);
        text += QLatin1String(" B");
        return text;
    }
    if (bytes < 1024 * 1024) {
        const qint64 whole = bytes / 1024;
        int tenth = static_cast<int>(((bytes % 1024) * 10 + 512) / 1024);
        qint64 roundedWhole = whole;
        if (tenth == 10) {
            tenth = 0;
            ++roundedWhole;
        }
        appendDecimal(text, roundedWhole);
        text += QLatin1Char('.');
        appendDecimal(text, tenth);
        text += QLatin1String(" KB");
        return text;
    }
    const qint64 unit = 1024 * 1024;
    const qint64 whole = bytes / unit;
    int cents = static_cast<int>(((bytes % unit) * 100 + unit / 2) / unit);
    qint64 roundedWhole = whole;
    if (cents == 100) {
        cents = 0;
        ++roundedWhole;
    }
    appendDecimal(text, roundedWhole);
    text += QLatin1Char('.');
    appendDecimal(text, cents, 2);
    text += QLatin1String(" MB");
    return text;
}

QString hexText(const QByteArray &bytes)
{
    QString text;
    reserveHexText(text, bytes.size());
    appendHexText(text, bytes);
    return text;
}

void appendHexText(QString &text, const QByteArray &bytes)
{
    for (const unsigned char byte : bytes) {
        if (!text.isEmpty()) {
            text += QLatin1Char(' ');
        }
        text += QLatin1Char(kHexDigits[byte >> 4]);
        text += QLatin1Char(kHexDigits[byte & 0x0f]);
    }
}

QByteArray parseHexText(const QString &value, bool *ok, QString *error)
{
    QByteArray result;
    result.reserve(value.size() / 2);

    int compactCount = 0;
    int firstInvalid = -1;
    int highNibble = -1;
    for (int i = 0; i < value.size();) {
        if (isHexPrefix(value, i)) {
            i += 2;
            continue;
        }
        const QChar ch = value.at(i++);
        if (isHexSeparator(ch)) {
            continue;
        }

        ++compactCount;
        const int nibble = hexValue(ch);
        if (nibble < 0) {
            if (firstInvalid < 0) {
                firstInvalid = compactCount;
            }
            continue;
        }
        if (firstInvalid >= 0) {
            continue;
        }
        if (highNibble < 0) {
            highNibble = nibble;
        } else {
            result.append(static_cast<char>((highNibble << 4) | nibble));
            highNibble = -1;
        }
    }

    if (compactCount == 0) {
        if (ok) {
            *ok = false;
        }
        if (error) {
            *error = latin1("No hex bytes");
        }
        return {};
    }
    if (compactCount % 2 != 0) {
        if (ok) {
            *ok = false;
        }
        if (error) {
            *error = latin1("Odd hex digits");
        }
        return {};
    }
    if (firstInvalid >= 0) {
        if (ok) {
            *ok = false;
        }
        if (error) {
            *error = latin1("Invalid hex at ");
            *error += QString::number(firstInvalid);
        }
        return {};
    }

    if (ok) {
        *ok = true;
    }
    return result;
}

QString visibleString(const QString &value)
{
    int firstEscaped = -1;
    for (int i = 0; i < value.size(); ++i) {
        if (needsVisibleEscape(value.at(i))) {
            firstEscaped = i;
            break;
        }
    }
    if (firstEscaped < 0) {
        return value;
    }

    QString text;
    text.reserve(value.size() + 8);
    text.append(value.constData(), firstEscaped);
    for (int i = firstEscaped; i < value.size(); ++i) {
        const QChar ch = value.at(i);
        if (needsVisibleEscape(ch)) {
            appendVisibleChar(text, ch);
        } else {
            text += ch;
        }
    }
    return text;
}

QString visibleText(const QByteArray &bytes)
{
    if (bytes.isEmpty()) {
        return {};
    }
    const AsciiScan ascii = scanAsciiBytes(bytes);
    if (ascii.isAscii) {
        return visibleAsciiText(bytes, ascii.firstEscaped);
    }

    QTextCodec::ConverterState state;
    const QString decoded = QTextCodec::codecForName("UTF-8")->toUnicode(bytes.constData(), bytes.size(), &state);
    if (state.invalidChars > 0) {
        return hexText(bytes);
    }

    return visibleString(decoded);
}

}
