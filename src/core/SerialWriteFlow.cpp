#include "SerialWriteFlow.h"
#include "StringUtils.h"

namespace SerialWriteFlow {

SerialWriteFeedback notOpen()
{
    SerialWriteFeedback feedback;
    feedback.outcome = SerialWriteOutcome::NotOpen;
    feedback.statusMessage = latin1("Serial port is not open");
    return feedback;
}

SerialWriteFeedback failure(const QString &error)
{
    SerialWriteFeedback feedback;
    feedback.outcome = SerialWriteOutcome::Failed;
    feedback.errorLogMessage = latin1("Write failed: ");
    feedback.errorLogMessage += error;
    return feedback;
}

SerialWriteFeedback accepted()
{
    SerialWriteFeedback feedback;
    feedback.outcome = SerialWriteOutcome::Accepted;
    feedback.accepted = true;
    feedback.updateStatus = true;
    feedback.appendTxLog = true;
    return feedback;
}

}
