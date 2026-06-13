#pragma once

#include <QString>

enum class FileSendFailureKind {
    Busy,
    Empty,
    ReadError,
};

struct FileSendFailureFeedback {
    FileSendFailureKind kind = FileSendFailureKind::ReadError;
    bool showStatus = false;
    bool showDialog = false;
    bool appendErrorLog = false;
    QString statusMessage;
    QString dialogTitle;
    QString dialogMessage;
    QString errorLogMessage;
};

namespace FileSendFlow {

QString notOpenStatus();
FileSendFailureFeedback startFailure(const QString &path, const QString &error);
QString txLogMessage(const QString &fileName, qint64 totalBytes);

}
