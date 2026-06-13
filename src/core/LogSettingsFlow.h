#pragma once

#include <QString>

struct LogPathFeedback {
    bool changed = false;
    QString statusMessage;
};

struct LogEnabledFeedback {
    bool clearFailure = false;
    QString statusMessage;
};

namespace LogSettingsFlow {

LogPathFeedback pathChanged(const QString &currentPath, const QString &requestedPath);
LogEnabledFeedback enabledChanged(bool enabled);

}
