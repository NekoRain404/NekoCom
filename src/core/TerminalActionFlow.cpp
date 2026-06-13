#include "TerminalActionFlow.h"
#include "StringUtils.h"

namespace TerminalActionFlow {

TerminalCopyFeedback copyFeedback(TerminalCopyAction action, const QString &text)
{
    if (text.isEmpty()) {
        switch (action) {
        case TerminalCopyAction::Selection:
            return {false, latin1("No terminal selection to copy")};
        case TerminalCopyAction::Text:
            return {false, latin1("No terminal text to copy")};
        case TerminalCopyAction::RxHex:
            return {false, latin1("No RX hex to copy")};
        case TerminalCopyAction::TxHex:
            return {false, latin1("No TX hex to copy")};
        case TerminalCopyAction::AllHex:
            return {false, latin1("No hex data to copy")};
        }
    }

    switch (action) {
    case TerminalCopyAction::Selection:
        return {true, latin1("Selection copied")};
    case TerminalCopyAction::Text:
        return {true, latin1("Terminal text copied")};
    case TerminalCopyAction::RxHex:
        return {true, latin1("RX hex copied")};
    case TerminalCopyAction::TxHex:
        return {true, latin1("TX hex copied")};
    case TerminalCopyAction::AllHex:
        return {true, latin1("All hex copied")};
    }
    return {};
}

TerminalExportCheck exportCheck(int entryCount)
{
    if (entryCount <= 0) {
        return {false, latin1("No terminal text to export")};
    }
    return {true, {}};
}

TerminalExportFailure exportFailure(const QString &path, const QString &error)
{
    QString message = latin1("Failed to write file:\n");
    message += path;
    message += QLatin1Char('\n');
    message += error;
    return {
        latin1("NekoCom"),
        message,
        joinLatin1("Export failed: ", error),
    };
}

TerminalPauseFeedback pauseFeedback(bool paused)
{
    if (paused) {
        return {true, false, false, true, latin1("Display paused")};
    }
    return {false, true, true, true, latin1("Display resumed")};
}

TerminalInspectorFeedback inspectorVisibilityFeedback(bool visible, bool displayPaused)
{
    return {visible && !displayPaused, visible ? latin1("Inspector shown") : latin1("Inspector hidden")};
}

bool shouldRenderInspector(bool inspectorVisible, bool displayPaused)
{
    return inspectorVisible && !displayPaused;
}

QString exportSuccessMessage()
{
    return latin1("Terminal exported");
}

QString clearMessage()
{
    return latin1("Terminal cleared");
}

QString filtersResetMessage()
{
    return latin1("Filters reset");
}

}
