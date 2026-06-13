#pragma once

#include "TerminalDocument.h"

#include <QString>

struct TerminalRenderOptions {
    QString searchText;
    bool showHex = false;
    bool showTimestamp = true;
    bool showInfo = true;
    bool showDebug = true;
    bool showData = true;
    bool showWarn = true;
    bool showError = true;
    bool showTx = true;
    QString inboundColor;
};

struct InspectorRenderResult {
    QString hex;
    QString binary;
    QString structure;
};

enum class InspectorRenderPage {
    Hex,
    Binary,
    Structure,
};

class TerminalRenderer
{
public:
    static QString terminalHtml(const TerminalDocument &document, const TerminalRenderOptions &options);
    static InspectorRenderResult inspectorText(const TerminalDocument &document,
                                               InspectorRenderPage page,
                                               int byteLimit);
    static QString byteCount(qint64 bytes);

private:
    static bool levelVisible(LogLevel level, const TerminalRenderOptions &options);
};
