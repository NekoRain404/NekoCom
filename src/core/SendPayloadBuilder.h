#pragma once

#include <QByteArray>
#include <QString>

enum class SendInputMode {
    Text,
    Hex,
};

enum class SendLineEnding {
    Crlf,
    Lf,
    Cr,
    None,
};

struct SendPayloadRequest {
    QString raw;
    SendInputMode mode = SendInputMode::Text;
    SendLineEnding lineEnding = SendLineEnding::Crlf;
    int maxBytes = 1024 * 1024;
};

struct SendPayloadResult {
    bool ok = true;
    QByteArray payload;
    QString label;
    QString displayText;
    QString error;
};

namespace SendPayloadBuilder {

SendLineEnding lineEndingFromSetting(const QString &lineEnding);
int lineEndingIndex(SendLineEnding lineEnding);
SendLineEnding lineEndingFromIndex(int index);
QString lineEndingLabel(SendLineEnding lineEnding);
QByteArray lineEndingBytes(SendLineEnding lineEnding);
SendPayloadResult build(const SendPayloadRequest &request);

}
