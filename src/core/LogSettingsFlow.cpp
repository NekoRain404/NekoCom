#include "LogSettingsFlow.h"
#include "StringUtils.h"

namespace LogSettingsFlow {

LogPathFeedback pathChanged(const QString &currentPath, const QString &requestedPath)
{
    if (currentPath == requestedPath) {
        return {false, {}};
    }
    return {true, latin1("Log path updated")};
}

LogEnabledFeedback enabledChanged(bool enabled)
{
    return {
        enabled,
        enabled ? latin1("Logging enabled") : latin1("Logging disabled"),
    };
}

}
