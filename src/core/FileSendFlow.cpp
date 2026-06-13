#include "FileSendFlow.h"
#include "StringUtils.h"
#include "ByteFormat.h"


namespace FileSendFlow {

QString notOpenStatus()
{
    return latin1("Serial port is not open");
}

FileSendFailureFeedback startFailure(const QString &path, const QString &error)
{
    FileSendFailureFeedback feedback;
    if (error == latin1("A file transfer is already running")) {
        feedback.kind = FileSendFailureKind::Busy;
        feedback.showStatus = true;
        feedback.statusMessage = error;
        return feedback;
    }
    if (error == latin1("Selected file is empty")) {
        feedback.kind = FileSendFailureKind::Empty;
        feedback.showStatus = true;
        feedback.statusMessage = error;
        return feedback;
    }

    feedback.kind = FileSendFailureKind::ReadError;
    feedback.showDialog = true;
    feedback.appendErrorLog = true;
    feedback.dialogTitle = latin1("NekoCom");
    feedback.dialogMessage = latin1("Failed to read file:\n");
    feedback.dialogMessage += path;
    feedback.dialogMessage += QLatin1Char('\n');
    feedback.dialogMessage += error;
    feedback.errorLogMessage = latin1("File read failed: ");
    feedback.errorLogMessage += error;
    return feedback;
}

QString txLogMessage(const QString &fileName, qint64 totalBytes)
{
    QString message = latin1("File: ");
    message += fileName;
    message += QLatin1String(" (");
    ByteFormat::appendUnsignedNumber(message, totalBytes < 0 ? 0 : static_cast<quint64>(totalBytes));
    message += QLatin1String(" bytes)");
    return message;
}

}
