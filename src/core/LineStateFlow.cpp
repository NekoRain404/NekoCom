#include "LineStateFlow.h"
#include "StringUtils.h"

namespace {

const char *lineName(SerialLine line)
{
    return line == SerialLine::Dtr ? "DTR" : "RTS";
}
}

LineStateFeedback LineStateFlow::feedback(SerialLine line, bool enabled, const QString &error)
{
    const char *name = lineName(line);
    QString preset = latin1(name);
    preset += QLatin1String(" preset saved");

    QString success = latin1(name);
    success += enabled ? QLatin1String(" on") : QLatin1String(" off");

    QString failure = latin1(name);
    failure += QLatin1String(" update failed: ");
    failure += error;

    return {preset, success, failure};
}
