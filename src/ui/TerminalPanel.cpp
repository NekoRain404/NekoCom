#include "TerminalPanel.h"

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QStyle>
#include <QMenu>
#include <QPushButton>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QSplitter>
#include <QTabWidget>
#include <QTextEdit>
#include <QToolButton>
#include <QVBoxLayout>
#include "StringUtils.h"

namespace {

QToolButton *buttonForAction(QAction *action, const char *buttonText = nullptr)
{
    auto *button = new QToolButton;
    button->setDefaultAction(action);
    button->setToolButtonStyle(Qt::ToolButtonTextOnly);
    if (buttonText) {
        button->setText(latin1(buttonText));
    }
    return button;
}
}

TerminalPanel::TerminalPanel(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
}

void TerminalPanel::setActionCallback(void *context, ActionCallback callback)
{
    m_actionContext = context;
    m_actionCallback = callback;
}

void TerminalPanel::setDisplayChangedCallback(void *context, VoidCallback callback)
{
    m_displayChangedContext = context;
    m_displayChangedCallback = callback;
}

void TerminalPanel::setPauseChangedCallback(void *context, BoolCallback callback)
{
    m_pauseChangedContext = context;
    m_pauseChangedCallback = callback;
}

void TerminalPanel::setInspectorVisibleChangedCallback(void *context, BoolCallback callback)
{
    m_inspectorVisibleContext = context;
    m_inspectorVisibleCallback = callback;
}

void TerminalPanel::setInspectorPageChangedCallback(void *context, VoidCallback callback)
{
    m_inspectorPageContext = context;
    m_inspectorPageCallback = callback;
}

void TerminalPanel::setContextAvailabilityCallback(void *context, ContextAvailabilityCallback callback)
{
    m_contextAvailabilityContext = context;
    m_contextAvailabilityCallback = callback;
}

void TerminalPanel::applyDisplaySettings(bool autoScroll, bool timestamp, bool wrapLines, bool receiveHex)
{
    const QSignalBlocker autoScrollBlocker(m_autoScrollCheck);
    const QSignalBlocker timestampBlocker(m_timestampCheck);
    const QSignalBlocker wrapBlocker(m_wrapCheck);
    const QSignalBlocker hexViewBlocker(m_hexViewCheck);
    if (m_autoScrollCheck) m_autoScrollCheck->setChecked(autoScroll);
    if (m_timestampCheck) m_timestampCheck->setChecked(timestamp);
    if (m_wrapCheck) m_wrapCheck->setChecked(wrapLines);
    if (m_hexViewCheck) m_hexViewCheck->setChecked(receiveHex);
    if (m_terminal) {
        m_terminal->setLineWrapMode(wrapLines ? QTextEdit::WidgetWidth : QTextEdit::NoWrap);
    }
}

void TerminalPanel::setTerminalFont(const QFont &font)
{
    if (m_terminal) m_terminal->setFont(font);
    if (m_hexView) m_hexView->setFont(font);
    if (m_binaryView) m_binaryView->setFont(font);
    if (m_structureView) m_structureView->setFont(font);
}

void TerminalPanel::setTerminalHtml(const QString &html)
{
    if (m_terminal) {
        m_terminal->setHtml(html);
    }
}

void TerminalPanel::scrollTerminalToEnd()
{
    if (m_terminal) {
        m_terminal->verticalScrollBar()->setValue(m_terminal->verticalScrollBar()->maximum());
    }
}

void TerminalPanel::setInspectorVisible(bool visible)
{
    if (m_inspectorTabs) {
        m_inspectorTabs->setVisible(visible);
    }
    if (m_inspectorButton && m_inspectorButton->isChecked() != visible) {
        const QSignalBlocker blocker(m_inspectorButton);
        m_inspectorButton->setChecked(visible);
    }
}

bool TerminalPanel::inspectorVisible() const
{
    return m_inspectorTabs && m_inspectorTabs->isVisible();
}

TerminalPanel::InspectorPage TerminalPanel::activeInspectorPage() const
{
    if (!m_inspectorTabs || m_inspectorTabs->currentWidget() == m_hexView) {
        return HexPage;
    }
    if (m_inspectorTabs->currentWidget() == m_binaryView) {
        return BinaryPage;
    }
    return StructurePage;
}

void TerminalPanel::setHexText(const QString &text)
{
    if (m_hexView) m_hexView->setPlainText(text);
}

void TerminalPanel::setBinaryText(const QString &text)
{
    if (m_binaryView) m_binaryView->setPlainText(text);
}

void TerminalPanel::setStructureText(const QString &text)
{
    if (m_structureView) m_structureView->setPlainText(text);
}

void TerminalPanel::resetFilters()
{
    const QSignalBlocker infoBlocker(m_infoFilter);
    const QSignalBlocker debugBlocker(m_debugFilter);
    const QSignalBlocker dataBlocker(m_dataFilter);
    const QSignalBlocker warnBlocker(m_warnFilter);
    const QSignalBlocker errorBlocker(m_errorFilter);
    const QSignalBlocker txBlocker(m_txFilter);
    const QSignalBlocker searchBlocker(m_searchEdit);
    for (QAction *action : {m_infoFilter, m_debugFilter, m_dataFilter, m_warnFilter, m_errorFilter, m_txFilter}) {
        if (action) action->setChecked(true);
    }
    if (m_searchEdit) m_searchEdit->clear();
    notifyDisplayChanged();
}

QString TerminalPanel::searchText() const
{
    return m_searchEdit ? m_searchEdit->text() : QString();
}

QString TerminalPanel::selectedText() const
{
    if (!m_terminal) {
        return {};
    }
    return m_terminal->textCursor().selectedText().replace(QChar::ParagraphSeparator, QLatin1Char('\n'));
}

bool TerminalPanel::autoScrollEnabled() const
{
    return m_autoScrollCheck && m_autoScrollCheck->isChecked();
}

bool TerminalPanel::timestampEnabled() const
{
    return m_timestampCheck && m_timestampCheck->isChecked();
}

bool TerminalPanel::receiveHexEnabled() const
{
    return m_hexViewCheck && m_hexViewCheck->isChecked();
}

bool TerminalPanel::wrapLinesEnabled() const
{
    return m_wrapCheck && m_wrapCheck->isChecked();
}

bool TerminalPanel::levelVisible(LogLevel level) const
{
    switch (level) {
    case LogLevel::Info: return m_infoFilter && m_infoFilter->isChecked();
    case LogLevel::Debug: return m_debugFilter && m_debugFilter->isChecked();
    case LogLevel::Data: return m_dataFilter && m_dataFilter->isChecked();
    case LogLevel::Warn: return m_warnFilter && m_warnFilter->isChecked();
    case LogLevel::Error: return m_errorFilter && m_errorFilter->isChecked();
    case LogLevel::Tx: return m_txFilter && m_txFilter->isChecked();
    }
    return true;
}

void TerminalPanel::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *splitter = new QSplitter(Qt::Vertical);
    splitter->setHandleWidth(2);

    auto *frame = new QFrame;
    frame->setObjectName(latin1("p"));
    auto *layout = new QVBoxLayout(frame);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto *toolbar = new QFrame;
    toolbar->setObjectName(latin1("tt"));
    auto *toolbarLayout = new QHBoxLayout(toolbar);
    toolbarLayout->setContentsMargins(10, 7, 10, 7);
    toolbarLayout->setSpacing(6);

    auto *clearButton = new QPushButton(latin1("Clear"));
    auto *viewButton = new QToolButton;
    viewButton->setText(latin1("View"));
    viewButton->setPopupMode(QToolButton::InstantPopup);
    auto *viewMenu = new QMenu(viewButton);
    m_autoScrollCheck = viewMenu->addAction(latin1("Follow terminal"));
    m_timestampCheck = viewMenu->addAction(latin1("Timestamp"));
    m_hexViewCheck = viewMenu->addAction(latin1("RX as HEX"));
    m_wrapCheck = viewMenu->addAction(latin1("Wrap lines"));
    m_pauseDisplayCheck = viewMenu->addAction(latin1("Pause display"));
    m_pauseDisplayCheck->setToolTip(latin1("Pause terminal rendering while data keeps being received"));
    for (QAction *action : {m_autoScrollCheck, m_timestampCheck, m_hexViewCheck, m_wrapCheck, m_pauseDisplayCheck}) {
        action->setCheckable(true);
    }
    m_autoScrollCheck->setToolTip(latin1("Keep the terminal scrolled to new data"));
    m_hexViewCheck->setToolTip(latin1("Show received payload bytes as HEX in the terminal"));
    m_autoScrollCheck->setChecked(true);
    m_timestampCheck->setChecked(true);
    m_wrapCheck->setChecked(true);
    viewMenu->addSeparator();
    m_infoFilter = viewMenu->addAction(latin1("INFO"));
    m_debugFilter = viewMenu->addAction(latin1("DEBUG"));
    m_dataFilter = viewMenu->addAction(latin1("DATA"));
    m_warnFilter = viewMenu->addAction(latin1("WARN"));
    m_errorFilter = viewMenu->addAction(latin1("ERROR"));
    m_txFilter = viewMenu->addAction(latin1("TX"));
    for (QAction *action : {m_infoFilter, m_debugFilter, m_dataFilter, m_warnFilter, m_errorFilter, m_txFilter}) {
        action->setCheckable(true);
        action->setChecked(true);
    }
    viewMenu->addSeparator();
    auto *resetFilterAction = viewMenu->addAction(latin1("Reset filters"));
    viewButton->setMenu(viewMenu);

    m_inspectorButton = new QToolButton;
    m_inspectorButton->setText(latin1("Inspect"));
    m_inspectorButton->setCheckable(true);
    m_inspectorButton->setToolTip(latin1("Show HEX, binary, and structure inspector panes"));

    m_searchEdit = new QLineEdit;
    m_searchEdit->setPlaceholderText(latin1("Search..."));
    m_searchEdit->setMinimumWidth(180);

    auto *exportButton = new QToolButton;
    exportButton->setText(latin1("Export"));

    toolbarLayout->addWidget(clearButton);
    toolbarLayout->addWidget(m_inspectorButton);
    toolbarLayout->addWidget(viewButton);
    toolbarLayout->addStretch(1);
    m_connectionLabel = new QLabel;
    m_connectionLabel->setProperty("t", "m");
    m_connectionLabel->setMinimumWidth(100);
    m_connectionLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    toolbarLayout->addWidget(m_searchEdit, 2);
    toolbarLayout->addWidget(m_connectionLabel);
    toolbarLayout->addWidget(exportButton);
    layout->addWidget(toolbar);

    m_terminal = new QTextEdit;
    m_terminal->setObjectName(latin1("term"));
    m_terminal->setReadOnly(true);
    m_terminal->setContextMenuPolicy(Qt::CustomContextMenu);
    m_terminal->setLineWrapMode(QTextEdit::WidgetWidth);
    layout->addWidget(m_terminal, 1);
    splitter->addWidget(frame);

    m_inspectorTabs = new QTabWidget;
    m_hexView = new QTextEdit;
    m_binaryView = new QTextEdit;
    m_structureView = new QTextEdit;
    for (QTextEdit *view : {m_hexView, m_binaryView, m_structureView}) {
        view->setReadOnly(true);
        view->setObjectName(latin1("mono"));
    }
    m_inspectorTabs->addTab(m_hexView, latin1("Hex View"));
    m_inspectorTabs->addTab(m_binaryView, latin1("Binary"));
    m_inspectorTabs->addTab(m_structureView, latin1("Structure"));
    m_inspectorTabs->hide();
    splitter->addWidget(m_inspectorTabs);
    splitter->setStretchFactor(0, 7);
    splitter->setStretchFactor(1, 3);
    root->addWidget(splitter, 1);

    connect(clearButton, &QPushButton::clicked, this, [this]() { notifyAction(Clear); });
    connect(resetFilterAction, &QAction::triggered, this, [this]() { notifyAction(ResetFilters); });
    connect(exportButton, &QToolButton::clicked, this, [this]() { notifyAction(Export); });
    connect(m_terminal, &QTextEdit::customContextMenuRequested, this, &TerminalPanel::showContextMenu);
    connect(m_searchEdit, &QLineEdit::textChanged, this, [this]() { notifyDisplayChanged(); });
    connect(m_autoScrollCheck, &QAction::toggled, this, [this]() { notifyDisplayChanged(); });
    connect(m_timestampCheck, &QAction::toggled, this, [this]() { notifyDisplayChanged(); });
    connect(m_hexViewCheck, &QAction::toggled, this, [this]() { notifyDisplayChanged(); });
    connect(m_wrapCheck, &QAction::toggled, this, [this](bool enabled) {
        if (m_terminal) {
            m_terminal->setLineWrapMode(enabled ? QTextEdit::WidgetWidth : QTextEdit::NoWrap);
        }
        notifyDisplayChanged();
    });
    connect(m_pauseDisplayCheck, &QAction::toggled, this, [this](bool paused) {
        notifyPauseChanged(paused);
    });
    connect(m_inspectorButton, &QToolButton::toggled, this, [this](bool visible) {
        setInspectorVisible(visible);
        notifyInspectorVisibleChanged(visible);
    });
    connect(m_inspectorTabs, &QTabWidget::currentChanged, this, [this]() {
        notifyInspectorPageChanged();
    });
    for (QAction *action : {m_infoFilter, m_debugFilter, m_dataFilter, m_warnFilter, m_errorFilter, m_txFilter}) {
        connect(action, &QAction::toggled, this, [this]() { notifyDisplayChanged(); });
    }
}

void TerminalPanel::focusSearch()
{
    if (m_searchEdit) {
        m_searchEdit->setFocus();
        m_searchEdit->selectAll();
    }
}

void TerminalPanel::setConnectionStatus(bool connected, const QString &portName)
{
    if (!m_connectionLabel) {
        return;
    }
    if (connected) {
        m_connectionLabel->setText(QString::fromUtf8("● ") + portName);
        m_connectionLabel->setProperty("t", "ok");
    } else {
        m_connectionLabel->setText(QString::fromUtf8("○ Disconnected"));
        m_connectionLabel->setProperty("t", "m");
    }
    m_connectionLabel->style()->unpolish(m_connectionLabel);
    m_connectionLabel->style()->polish(m_connectionLabel);
}

void TerminalPanel::showContextMenu(const QPoint &pos)
{
    QMenu menu(this);
    QAction *copySelectionAction = menu.addAction(latin1("Copy selection"));
    copySelectionAction->setEnabled(m_terminal && m_terminal->textCursor().hasSelection());
    QAction *copyTextAction = menu.addAction(latin1("Copy text"));
    QAction *copyRxHexAction = menu.addAction(latin1("Copy RX hex"));
    QAction *copyTxHexAction = menu.addAction(latin1("Copy TX hex"));
    QAction *copyAllHexAction = menu.addAction(latin1("Copy all hex"));
    bool hasRx = false;
    bool hasTx = false;
    bool hasAny = false;
    if (m_contextAvailabilityCallback) {
        m_contextAvailabilityCallback(m_contextAvailabilityContext, &hasRx, &hasTx, &hasAny);
    }
    copyRxHexAction->setEnabled(hasRx);
    copyTxHexAction->setEnabled(hasTx);
    copyAllHexAction->setEnabled(hasAny);
    menu.addSeparator();
    QAction *exportAction = menu.addAction(latin1("Export..."));
    QAction *clearAction = menu.addAction(latin1("Clear"));
    const QAction *chosen = menu.exec(m_terminal->viewport()->mapToGlobal(pos));
    if (chosen == copySelectionAction) {
        notifyAction(CopySelection);
    } else if (chosen == copyTextAction) {
        notifyAction(CopyText);
    } else if (chosen == copyRxHexAction) {
        notifyAction(CopyRxHex);
    } else if (chosen == copyTxHexAction) {
        notifyAction(CopyTxHex);
    } else if (chosen == copyAllHexAction) {
        notifyAction(CopyAllHex);
    } else if (chosen == exportAction) {
        notifyAction(Export);
    } else if (chosen == clearAction) {
        notifyAction(Clear);
    }
}

void TerminalPanel::notifyAction(Action action)
{
    if (m_actionCallback) {
        m_actionCallback(m_actionContext, action);
    }
}

void TerminalPanel::notifyDisplayChanged()
{
    if (m_displayChangedCallback) {
        m_displayChangedCallback(m_displayChangedContext);
    }
}

void TerminalPanel::notifyPauseChanged(bool paused)
{
    if (m_pauseChangedCallback) {
        m_pauseChangedCallback(m_pauseChangedContext, paused);
    }
}

void TerminalPanel::notifyInspectorVisibleChanged(bool visible)
{
    if (m_inspectorVisibleCallback) {
        m_inspectorVisibleCallback(m_inspectorVisibleContext, visible);
    }
}

void TerminalPanel::notifyInspectorPageChanged()
{
    if (m_inspectorPageCallback) {
        m_inspectorPageCallback(m_inspectorPageContext);
    }
}
