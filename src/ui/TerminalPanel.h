#pragma once

#include "TerminalDocument.h"

#include <QWidget>

class QAction;
class QFont;
class QLabel;
class QLineEdit;
class QTabWidget;
class QTextEdit;
class QToolButton;

class TerminalPanel : public QWidget
{
public:
    enum Action {
        Clear,
        Export,
        ResetFilters,
        CopySelection,
        CopyText,
        CopyRxHex,
        CopyTxHex,
        CopyAllHex,
    };

    enum InspectorPage {
        HexPage,
        BinaryPage,
        StructurePage,
    };

    using ActionCallback = void (*)(void *context, Action action);
    using VoidCallback = void (*)(void *context);
    using BoolCallback = void (*)(void *context, bool enabled);
    using ContextAvailabilityCallback = void (*)(void *context, bool *hasRx, bool *hasTx, bool *hasAny);

    explicit TerminalPanel(QWidget *parent = nullptr);

    void setActionCallback(void *context, ActionCallback callback);
    void setDisplayChangedCallback(void *context, VoidCallback callback);
    void setPauseChangedCallback(void *context, BoolCallback callback);
    void setInspectorVisibleChangedCallback(void *context, BoolCallback callback);
    void setInspectorPageChangedCallback(void *context, VoidCallback callback);
    void setContextAvailabilityCallback(void *context, ContextAvailabilityCallback callback);

    void applyDisplaySettings(bool autoScroll, bool timestamp, bool wrapLines, bool receiveHex);
    void setTerminalFont(const QFont &font);
    void setTerminalHtml(const QString &html);
    void scrollTerminalToEnd();
    void setInspectorVisible(bool visible);
    bool inspectorVisible() const;
    InspectorPage activeInspectorPage() const;
    void setHexText(const QString &text);
    void setBinaryText(const QString &text);
    void setStructureText(const QString &text);
    void resetFilters();
    void focusSearch();
    void setConnectionStatus(bool connected, const QString &portName);

    QString searchText() const;
    QString selectedText() const;
    bool autoScrollEnabled() const;
    bool timestampEnabled() const;
    bool receiveHexEnabled() const;
    bool wrapLinesEnabled() const;
    bool levelVisible(LogLevel level) const;

private:
    void buildUi();
    void showContextMenu(const QPoint &pos);
    void notifyAction(Action action);
    void notifyDisplayChanged();
    void notifyPauseChanged(bool paused);
    void notifyInspectorVisibleChanged(bool visible);
    void notifyInspectorPageChanged();

    void *m_actionContext = nullptr;
    ActionCallback m_actionCallback = nullptr;
    void *m_displayChangedContext = nullptr;
    VoidCallback m_displayChangedCallback = nullptr;
    void *m_pauseChangedContext = nullptr;
    BoolCallback m_pauseChangedCallback = nullptr;
    void *m_inspectorVisibleContext = nullptr;
    BoolCallback m_inspectorVisibleCallback = nullptr;
    void *m_inspectorPageContext = nullptr;
    VoidCallback m_inspectorPageCallback = nullptr;
    void *m_contextAvailabilityContext = nullptr;
    ContextAvailabilityCallback m_contextAvailabilityCallback = nullptr;

    QTextEdit *m_terminal = nullptr;
    QTabWidget *m_inspectorTabs = nullptr;
    QTextEdit *m_hexView = nullptr;
    QTextEdit *m_binaryView = nullptr;
    QTextEdit *m_structureView = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QToolButton *m_inspectorButton = nullptr;
    QAction *m_autoScrollCheck = nullptr;
    QAction *m_timestampCheck = nullptr;
    QAction *m_hexViewCheck = nullptr;
    QAction *m_wrapCheck = nullptr;
    QAction *m_pauseDisplayCheck = nullptr;
    QAction *m_infoFilter = nullptr;
    QAction *m_debugFilter = nullptr;
    QAction *m_dataFilter = nullptr;
    QAction *m_warnFilter = nullptr;
    QAction *m_errorFilter = nullptr;
    QAction *m_txFilter = nullptr;
    QLabel *m_connectionLabel = nullptr;
};
