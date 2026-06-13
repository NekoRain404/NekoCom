#pragma once

#include <QString>

enum class SessionAction {
    Create,
    Duplicate,
    Rename,
    Delete,
    Switch,
};

struct SessionActionCheck {
    bool allowed = true;
    QString statusMessage;
};

namespace SessionActionFlow {

SessionActionCheck canStart(SessionAction action, bool connected);
SessionActionCheck canSwitch(bool connected, int requestedRow, int currentRow);
QString successMessage(SessionAction action, const QString &name = QString());
QString deleteBlockedMessage();

}
