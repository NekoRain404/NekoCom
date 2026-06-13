#pragma once

#include <QString>

enum class SerialWriteOutcome {
    NotOpen,
    Failed,
    Accepted,
};

struct SerialWriteFeedback {
    SerialWriteOutcome outcome = SerialWriteOutcome::NotOpen;
    bool accepted = false;
    bool updateStatus = false;
    bool appendTxLog = false;
    QString statusMessage;
    QString errorLogMessage;
};

namespace SerialWriteFlow {

SerialWriteFeedback notOpen();
SerialWriteFeedback failure(const QString &error);
SerialWriteFeedback accepted();

}
