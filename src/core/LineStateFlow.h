#pragma once

#include <QString>

enum class SerialLine {
    Dtr,
    Rts,
};

struct LineStateFeedback {
    QString statusMessage;
    QString successLogMessage;
    QString failureLogMessage;
};

class LineStateFlow
{
public:
    static LineStateFeedback feedback(SerialLine line, bool enabled, const QString &error = QString());
};
