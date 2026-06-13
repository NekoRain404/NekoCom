#include "SessionActionFlow.h"
#include "StringUtils.h"

namespace SessionActionFlow {

SessionActionCheck canStart(SessionAction action, bool connected)
{
    if (action == SessionAction::Switch) {
        return {true, {}};
    }
    if (connected) {
        return {false, latin1("Disconnect before changing sessions")};
    }
    return {true, {}};
}

SessionActionCheck canSwitch(bool connected, int requestedRow, int currentRow)
{
    if (connected && requestedRow != currentRow) {
        return {false, latin1("Disconnect before switching sessions")};
    }
    return {true, {}};
}

QString successMessage(SessionAction action, const QString &name)
{
    switch (action) {
    case SessionAction::Create:
        return latin1("Created a new session profile");
    case SessionAction::Duplicate:
        return latin1("Session duplicated");
    case SessionAction::Rename:
        return latin1("Session renamed");
    case SessionAction::Delete:
        return joinLatin1("Deleted ", name);
    case SessionAction::Switch:
        return joinLatin1("Switched to ", name);
    }
    return {};
}

QString deleteBlockedMessage()
{
    return latin1("Keep at least one session");
}

}
