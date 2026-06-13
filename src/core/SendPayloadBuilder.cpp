#include "SendPayloadBuilder.h"

#include "ByteFormat.h"
#include "StringUtils.h"

namespace {

QString byteCountLabel(int bytes)
{
    QString text;
    ByteFormat::appendDecimal(text, bytes);
    text += QLatin1String(" B");
    return text;
}

}

namespace SendPayloadBuilder {

SendLineEnding lineEndingFromSetting(const QString &lineEnding)
{
    if (lineEnding.isEmpty()) {
        return SendLineEnding::Crlf;
    }
    switch (lineEnding.at(0).toLatin1()) {
    case 'L':
        return SendLineEnding::Lf;
    case 'N':
        return SendLineEnding::None;
    case 'C':
        return lineEnding.size() > 2 ? SendLineEnding::Crlf : SendLineEnding::Cr;
    default:
        return SendLineEnding::Crlf;
    }
}

int lineEndingIndex(SendLineEnding lineEnding)
{
    switch (lineEnding) {
    case SendLineEnding::Crlf:
        return 0;
    case SendLineEnding::Lf:
        return 1;
    case SendLineEnding::Cr:
        return 2;
    case SendLineEnding::None:
        return 3;
    }
    return 0;
}

SendLineEnding lineEndingFromIndex(int index)
{
    switch (index) {
    case 1:
        return SendLineEnding::Lf;
    case 2:
        return SendLineEnding::Cr;
    case 3:
        return SendLineEnding::None;
    default:
        return SendLineEnding::Crlf;
    }
}

QString lineEndingLabel(SendLineEnding lineEnding)
{
    switch (lineEnding) {
    case SendLineEnding::Crlf:
        return latin1("CR & LF (\\r\\n)");
    case SendLineEnding::Lf:
        return latin1("LF (\\n)");
    case SendLineEnding::Cr:
        return latin1("CR (\\r)");
    case SendLineEnding::None:
        return latin1("None");
    }
    return latin1("CR & LF (\\r\\n)");
}

QByteArray lineEndingBytes(SendLineEnding lineEnding)
{
    switch (lineEnding) {
    case SendLineEnding::Crlf:
        return QByteArray("\r\n", 2);
    case SendLineEnding::Lf:
        return QByteArray("\n", 1);
    case SendLineEnding::Cr:
        return QByteArray("\r", 1);
    case SendLineEnding::None:
        return {};
    }
    return {};
}

SendPayloadResult build(const SendPayloadRequest &request)
{
    SendPayloadResult result;
    const bool textMode = request.mode == SendInputMode::Text;
    const QByteArray ending = textMode ? lineEndingBytes(request.lineEnding) : QByteArray();
    const int maxBytes = request.maxBytes < 0 ? 0 : request.maxBytes;
    if (textMode && request.raw.size() > maxBytes - ending.size()) {
        result.ok = false;
        result.error = latin1("Payload exceeds 1 MiB");
        result.displayText = result.error;
        return result;
    }

    bool ok = true;
    result.payload = textMode ? request.raw.toUtf8() : ByteFormat::parseHexText(request.raw, &ok, &result.error);
    result.ok = ok;
    if (result.ok && textMode) {
        result.payload.append(ending);
    }
    if (result.ok && result.payload.size() > maxBytes) {
        result.ok = false;
        result.payload.clear();
        result.error = latin1("Payload exceeds 1 MiB");
    }
    if (!result.ok) {
        result.displayText = result.error;
        return result;
    }
    result.label = request.raw.isEmpty() ? lineEndingLabel(request.lineEnding) : request.raw;
    result.displayText = byteCountLabel(result.payload.size());
    return result;
}

}
