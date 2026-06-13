#pragma once

#include <QString>

enum class TerminalCopyAction {
    Selection,
    Text,
    RxHex,
    TxHex,
    AllHex,
};

struct TerminalCopyFeedback {
    bool copy = false;
    QString statusMessage;
};

struct TerminalPauseFeedback {
    bool stopRenderTimer = false;
    bool renderTerminal = false;
    bool renderInspector = false;
    bool updateStatus = false;
    QString statusMessage;
};

struct TerminalInspectorFeedback {
    bool renderInspector = false;
    QString statusMessage;
};

struct TerminalExportCheck {
    bool allowed = true;
    QString statusMessage;
};

struct TerminalExportFailure {
    QString dialogTitle;
    QString dialogMessage;
    QString errorLogMessage;
};

namespace TerminalActionFlow {

TerminalCopyFeedback copyFeedback(TerminalCopyAction action, const QString &text);
TerminalExportCheck exportCheck(int entryCount);
TerminalExportFailure exportFailure(const QString &path, const QString &error);
TerminalPauseFeedback pauseFeedback(bool paused);
TerminalInspectorFeedback inspectorVisibilityFeedback(bool visible, bool displayPaused);
bool shouldRenderInspector(bool inspectorVisible, bool displayPaused);
QString exportSuccessMessage();
QString clearMessage();
QString filtersResetMessage();

}
