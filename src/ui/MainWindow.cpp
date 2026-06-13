#include "MainWindow.h"

#include "ByteFormat.h"
#include "FileTransferPanel.h"
#include "LogPanel.h"
#include "SendPanel.h"
#include "SerialToolbar.h"
#include "SessionPanel.h"
#include "StatusPanel.h"
#include "TerminalPanel.h"
#include "TerminalRenderer.h"
#include "SettingsDialog.h"

#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSplitter>
#include <QTextStream>
#include <QTimer>
#include <QVBoxLayout>
#include <QShortcut>
#include <QKeySequence>
#include "StringUtils.h"

namespace {
constexpr int kInspectorByteLimit = 4096;

QFrame *panel()
{
    auto *frame = new QFrame;
    frame->setObjectName(latin1("p"));
    return frame;
}


QString terminalTextColor(const QString &theme)
{
    switch (theme.isEmpty() ? 0 : theme.at(0).toLatin1()) {
    case 'L':
        return latin1("#1f2a37");
    case 'S':
        return latin1("#2f3437");
    default:
        break;
    }
    return latin1("#d8dee9");
}

}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_sessionStore(&m_settings, &m_sessions, this)
{
    resize(1280, 760);
    setMinimumSize(1080, 640);
    setWindowTitle(latin1("NekoCom"));
    m_runtimeTimer = new QTimer(this);
    m_renderTimer = new QTimer(this);
    m_renderTimer->setSingleShot(true);
    m_fileTransfer.setPendingBytesCallback(this, [](void *context) -> qint64 {
        return static_cast<MainWindow *>(context)->m_serial.pendingWriteBytes();
    });
    m_fileTransfer.setWriteCallback(this, [](void *context, const QByteArray &chunk, QString *error) -> qint64 {
        auto *window = static_cast<MainWindow *>(context);
        const qint64 written = window->m_serial.write(chunk);
        if (written < 0 && error) {
            *error = window->m_serial.errorString();
        }
        return written;
    });
    m_fileTransfer.setProgressCallback(this, [](void *context, qint64 queued, qint64 total) {
        auto *window = static_cast<MainWindow *>(context);
        Q_UNUSED(queued);
        Q_UNUSED(total);
        window->updateFileTransferUi();
    });
    m_fileTransfer.setFinishedCallback(this, [](void *context, const QString &message) {
        auto *window = static_cast<MainWindow *>(context);
        window->updateFileTransferUi();
        window->showTransientStatus(message);
        window->updateStatus();
    });
    m_fileTransfer.setErrorCallback(this, [](void *context, const QString &message) {
        static_cast<MainWindow *>(context)->appendEntry(LogLevel::Error, joinLatin1("File transfer failed: ", message));
    });
    m_logWriter.setStatusCallback(this, [](void *context, const QString &message) {
        static_cast<MainWindow *>(context)->showTransientStatus(message);
    });
    m_settings.load();
    qApp->setStyleSheet(m_settings.styleSheet());
    m_sessionStore.load();
    buildUi();
    connectUi();
    showTransientStatus(SerialConnectionFlow::refreshPortsStatus(refreshPorts()));
    selectSession(m_sessions.currentRow(), false);
    applySettings(m_settings.data());
    appendEntry(LogLevel::Info, latin1("Ready. Select a port and connect."));
    appendEntry(LogLevel::Info, latin1("Shortcuts: Ctrl+D connect | Ctrl+Enter send | Ctrl+L clear | Ctrl+F search | Ctrl+P toggle send panel | F5 refresh ports"));
    if (m_terminalPanel) {
        m_terminalPanel->setConnectionStatus(false, QString());
    }
    if (m_sendPanel) {
        m_sendPanel->focusInput();
    }
    renderTerminal();
    renderHexView();
    updateStatus();
}

MainWindow::~MainWindow()
{
    m_sessionStore.flush();
    m_logWriter.close();
}

void MainWindow::buildUi()
{
    auto *central = new QWidget;
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *mainRow = new QHBoxLayout;
    mainRow->setContentsMargins(0, 0, 0, 0);
    mainRow->setSpacing(0);
    m_sessionPanel = new SessionPanel;
    mainRow->addWidget(m_sessionPanel);

    auto *workspace = new QWidget;
    auto *workspaceLayout = new QVBoxLayout(workspace);
    workspaceLayout->setContentsMargins(0, 0, 0, 0);
    workspaceLayout->setSpacing(0);
    m_serialToolbar = new SerialToolbar;
    workspaceLayout->addWidget(m_serialToolbar);

    m_splitter = new QSplitter(Qt::Horizontal);
    m_splitter->setHandleWidth(2);

    m_terminalPanel = new TerminalPanel;
    m_splitter->addWidget(m_terminalPanel);
    m_splitter->addWidget(buildRightPane());
    m_splitter->setStretchFactor(0, 1);
    m_splitter->setStretchFactor(1, 0);
    m_splitter->setSizes({880, 480});

    workspaceLayout->addWidget(m_splitter, 1);
    mainRow->addWidget(workspace, 1);
    root->addLayout(mainRow, 1);
    m_statusPanel = new StatusPanel;
    root->addWidget(m_statusPanel);

    setCentralWidget(central);
}

QWidget *MainWindow::buildRightPane()
{
    auto *right = new QWidget;
    right->setMinimumWidth(380);
    auto *layout = new QVBoxLayout(right);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->setSpacing(6);

    auto *inputPanel = panel();
    auto *inputLayout = new QVBoxLayout(inputPanel);
    inputLayout->setContentsMargins(10, 8, 10, 10);
    inputLayout->setSpacing(8);
    m_sendPanel = new SendPanel(m_settings.data());
    m_sendPanel->setHistory(m_settings.loadSendHistory());
    m_sendPanel->setMacros(m_settings.loadMacros());
    inputLayout->addWidget(m_sendPanel);
    m_fileTransferPanel = new FileTransferPanel;
    inputLayout->addWidget(m_fileTransferPanel);
    layout->addWidget(inputPanel);

    m_logPanel = new LogPanel;
    m_logPanel->setPath(m_settings.data().logPath);
    m_logPanel->setVisible(false);

    m_sendPanel->setSendRequestedCallback(this, [](void *context, const QByteArray &payload, const QString &label, bool *accepted) {
        static_cast<MainWindow *>(context)->sendBytes(payload, label, accepted);
    });
    m_sendPanel->setSendFileRequestedCallback(this, [](void *context, const QString &path) {
        static_cast<MainWindow *>(context)->sendFile(path);
    });
    m_sendPanel->setStatusMessageCallback(this, [](void *context, const QString &message) {
        static_cast<MainWindow *>(context)->showTransientStatus(message);
    });
    m_sendPanel->setHistoryChangedCallback(this, [](void *context, const QStringList &history) {
        static_cast<MainWindow *>(context)->m_settings.saveSendHistory(history);
    });
    m_sendPanel->setMacrosChangedCallback(this, [](void *context, const QStringList &macros) {
        static_cast<MainWindow *>(context)->m_settings.saveMacros(macros);
    });
    m_logPanel->setPathChangedCallback(this, [](void *context, const QString &path) {
        auto *window = static_cast<MainWindow *>(context);
        const LogPathFeedback feedback = LogSettingsFlow::pathChanged(window->m_logPathSetting, path);
        if (!feedback.changed) {
            return;
        }
        window->m_logPathSetting = path;
        window->m_logWriter.setPath(path);
        AppSettingsData data = window->m_settings.data();
        data.logPath = path;
        window->setSettingsData(data);
        window->showTransientStatus(feedback.statusMessage);
    });
    m_logPanel->setEnabledChangedCallback(this, [](void *context, bool enabled) {
        auto *window = static_cast<MainWindow *>(context);
        const LogEnabledFeedback feedback = LogSettingsFlow::enabledChanged(enabled);
        if (feedback.clearFailure) {
            window->m_logWriter.clearFailure();
        }
        AppSettingsData data = window->m_settings.data();
        data.saveLog = enabled;
        data.logPath = window->m_logPathSetting;
        window->setSettingsData(data);
        window->showTransientStatus(feedback.statusMessage);
    });
    m_fileTransferPanel->setCancelRequestedCallback(this, [](void *context) {
        static_cast<MainWindow *>(context)->cancelFileTransfer();
    });

    return right;
}

void MainWindow::connectUi()
{
    m_sessionPanel->setCreateRequestedCallback(this, [](void *context) {
        static_cast<MainWindow *>(context)->createSession();
    });
    m_sessionPanel->setDuplicateRequestedCallback(this, [](void *context) {
        static_cast<MainWindow *>(context)->duplicateSession();
    });
    m_sessionPanel->setRenameRequestedCallback(this, [](void *context) {
        static_cast<MainWindow *>(context)->renameCurrentSession();
    });
    m_sessionPanel->setDeleteRequestedCallback(this, [](void *context) {
        static_cast<MainWindow *>(context)->deleteCurrentSession();
    });
    m_sessionPanel->setRowSelectedCallback(this, [](void *context, int row) {
        static_cast<MainWindow *>(context)->selectSession(row);
    });
    m_terminalPanel->setActionCallback(this, [](void *context, TerminalPanel::Action action) {
        auto *window = static_cast<MainWindow *>(context);
        switch (action) {
        case TerminalPanel::Clear:
            window->clearTerminal();
            break;
        case TerminalPanel::Export:
            window->exportTerminal();
            break;
        case TerminalPanel::ResetFilters:
            window->resetFilters();
            break;
        case TerminalPanel::CopySelection:
            window->copyTerminalSelection();
            break;
        case TerminalPanel::CopyText:
            window->copyTerminalText();
            break;
        case TerminalPanel::CopyRxHex:
            window->copyTerminalHex(true);
            break;
        case TerminalPanel::CopyTxHex:
            window->copyTerminalTxHex();
            break;
        case TerminalPanel::CopyAllHex:
            window->copyTerminalHex(false);
            break;
        }
    });
    m_terminalPanel->setDisplayChangedCallback(this, [](void *context) {
        auto *window = static_cast<MainWindow *>(context);
        window->syncDisplaySettings();
        if (!window->m_displayPaused) {
            window->renderTerminal();
        }
    });
    m_terminalPanel->setPauseChangedCallback(this, [](void *context, bool paused) {
        auto *window = static_cast<MainWindow *>(context);
        window->m_displayPaused = paused;
        const TerminalPauseFeedback feedback = TerminalActionFlow::pauseFeedback(paused);
        if (feedback.stopRenderTimer) {
            if (window->m_renderTimer) {
                window->m_renderTimer->stop();
            }
        }
        if (feedback.renderTerminal) {
            window->renderTerminal();
        }
        if (feedback.renderInspector) {
            window->renderHexView();
        }
        if (feedback.updateStatus) {
            window->updateStatus();
        }
        window->showTransientStatus(feedback.statusMessage);
    });
    m_terminalPanel->setInspectorVisibleChangedCallback(this, [](void *context, bool visible) {
        auto *window = static_cast<MainWindow *>(context);
        window->m_inspectorVisible = visible;
        const TerminalInspectorFeedback feedback = TerminalActionFlow::inspectorVisibilityFeedback(visible, window->m_displayPaused);
        if (feedback.renderInspector) {
            window->renderHexView();
        }
        window->showTransientStatus(feedback.statusMessage);
    });
    m_terminalPanel->setInspectorPageChangedCallback(this, [](void *context) {
        auto *window = static_cast<MainWindow *>(context);
        if (TerminalActionFlow::shouldRenderInspector(window->m_inspectorVisible, window->m_displayPaused)) {
            window->renderHexView();
        }
    });
    m_terminalPanel->setContextAvailabilityCallback(this, [](void *context, bool *hasRx, bool *hasTx, bool *hasAny) {
        auto *window = static_cast<MainWindow *>(context);
        if (hasRx) *hasRx = window->m_terminalDocument.rxBytes() > 0;
        if (hasTx) *hasTx = window->m_terminalDocument.hasTransmittedBytes();
        if (hasAny) *hasAny = window->m_terminalDocument.rxBytes() + window->m_terminalDocument.txBytes() > 0;
    });
    m_serialToolbar->setConnectRequestedCallback(this, [](void *context) {
        auto *window = static_cast<MainWindow *>(context);
        window->setConnected(!window->m_connected);
    });
    m_serialToolbar->setDtrChangedCallback(this, [](void *context, bool enabled) {
        static_cast<MainWindow *>(context)->applyLineStateChange(SerialLine::Dtr, enabled);
    });
    m_serialToolbar->setRtsChangedCallback(this, [](void *context, bool enabled) {
        static_cast<MainWindow *>(context)->applyLineStateChange(SerialLine::Rts, enabled);
    });
    m_serialToolbar->setSettingsRequestedCallback(this, [](void *context) {
        static_cast<MainWindow *>(context)->openSettings();
    });
    m_serialToolbar->setRefreshRequestedCallback(this, [](void *context) {
        auto *window = static_cast<MainWindow *>(context);
        const bool hasPorts = window->refreshPorts();
        window->showTransientStatus(SerialConnectionFlow::refreshPortsStatus(hasPorts));
    });
    connect(m_runtimeTimer, &QTimer::timeout, this, [this]() {
        ++m_runtimeSeconds;
        updateStatus();
    });
    connect(m_renderTimer, &QTimer::timeout, this, [this]() {
        renderTerminal();
        renderHexView();
        updateStatus();
    });
    m_serialToolbar->setConfigChangedCallback(this, [](void *context) {
        auto *window = static_cast<MainWindow *>(context);
        window->updateCurrentSessionProfile();
        window->updateStatus();
    });
    m_serial.setReceivedCallback(this, [](void *context, const QByteArray &bytes) {
        static_cast<MainWindow *>(context)->readSerialData(bytes);
    });
    m_serial.setBytesWrittenCallback(this, [](void *context, const QByteArray &bytes) {
        auto *window = static_cast<MainWindow *>(context);
        window->m_terminalDocument.recordTxBytes(bytes);
        window->m_logWriter.writeAcceptedTx(bytes);
        if (window->m_fileTransfer.isActive()) {
            window->m_fileTransfer.pump();
        }
        window->updateStatus();
        const bool structureInspectorActive = !window->m_terminalPanel
            || window->m_terminalPanel->activeInspectorPage() == TerminalPanel::StructurePage;
        if (!window->m_displayPaused && structureInspectorActive) {
            window->renderHexView();
        }
    });
    m_serial.setPendingWriteBytesChangedCallback(this, [](void *context, qint64) {
        auto *window = static_cast<MainWindow *>(context);
        if (window->m_fileTransfer.isActive()) {
            window->m_fileTransfer.pump();
        }
        window->updateStatus();
    });
    m_serial.setErrorOccurredCallback(this, [](void *context, const QString &message) {
        auto *window = static_cast<MainWindow *>(context);
        window->appendEntry(LogLevel::Error, joinLatin1("Serial error: ", message));
        window->setConnected(false);
    });

    // Keyboard shortcuts
    auto *connectShortcut = new QShortcut(QKeySequence(latin1("Ctrl+D")), this);
    connect(connectShortcut, &QShortcut::activated, this, [this]() {
        setConnected(!m_connected);
    });
    auto *clearShortcut = new QShortcut(QKeySequence(latin1("Ctrl+L")), this);
    connect(clearShortcut, &QShortcut::activated, this, [this]() {
        clearTerminal();
    });
    auto *refreshShortcut = new QShortcut(QKeySequence(latin1("F5")), this);
    connect(refreshShortcut, &QShortcut::activated, this, [this]() {
        const bool hasPorts = refreshPorts();
        showTransientStatus(SerialConnectionFlow::refreshPortsStatus(hasPorts));
    });
    auto *searchShortcut = new QShortcut(QKeySequence(latin1("Ctrl+F")), this);
    connect(searchShortcut, &QShortcut::activated, this, [this]() {
        if (m_terminalPanel) {
            m_terminalPanel->focusSearch();
        }
    });
    auto *exportShortcut = new QShortcut(QKeySequence(latin1("Ctrl+Shift+E")), this);
    connect(exportShortcut, &QShortcut::activated, this, [this]() {
        exportTerminal();
    });
    auto *toggleRightPane = new QShortcut(QKeySequence(latin1("Ctrl+P")), this);
    connect(toggleRightPane, &QShortcut::activated, this, [this]() {
        m_rightPaneVisible = !m_rightPaneVisible;
        if (m_splitter) {
            if (m_rightPaneVisible) {
                m_splitter->setSizes({880, 480});
            } else {
                QList<int> sizes;
                sizes << m_splitter->width() << 0;
                m_splitter->setSizes(sizes);
            }
        }
        showTransientStatus(m_rightPaneVisible ? latin1("Send panel shown") : latin1("Send panel hidden"));
    });
}

bool MainWindow::refreshPorts()
{
    const QString previous = selectedPortName();
    const auto ports = m_serial.availablePorts();
    if (ports.isEmpty()) {
        const QString fallback = previous.isEmpty() ? m_sessions.current().config.portName : previous;
        if (m_serialToolbar) {
            m_serialToolbar->setPorts(ports, fallback);
        }
        return false;
    }
    QString fallback = previous;
    if (fallback.isEmpty()) {
        fallback = m_sessions.current().config.portName;
    }
    if (m_serialToolbar) {
        m_serialToolbar->setPorts(ports, fallback);
    }
    updateStatus();
    return true;
}

void MainWindow::refreshSessionList()
{
    if (!m_sessionPanel) {
        return;
    }
    QList<SessionPanelRow> rows;
    const QList<ConnectionSessionRow> stateRows = ConnectionUiState::sessionRows(m_sessions, m_connected);
    rows.reserve(stateRows.size());
    for (const ConnectionSessionRow &row : stateRows) {
        rows.append({
            row.name,
            row.port,
            row.profile,
            row.current,
            row.enabled,
        });
    }
    m_sessionPanel->setRows(rows, m_sessions.currentRow());
}

void MainWindow::selectSession(int row, bool persist)
{
    if (!m_sessions.isValid(row)) {
        return;
    }
    const SessionActionCheck check = SessionActionFlow::canSwitch(m_connected, row, m_sessions.currentRow());
    if (!check.allowed) {
        refreshSessionList();
        showTransientStatus(check.statusMessage);
        return;
    }
    if (row != m_sessions.currentRow()) {
        m_sessions.updateCurrentConfig(currentSerialConfig());
    }
    m_sessions.setCurrentRow(row);
    refreshSessionList();
    const Session &session = m_sessions.current();
    applySessionToControls(session);
    updateStatus();
    if (persist) {
        m_sessionStore.saveNow();
        showTransientStatus(SessionActionFlow::successMessage(SessionAction::Switch, session.name));
    }
}

void MainWindow::applySessionToControls(const Session &session)
{
    if (m_serialToolbar) {
        m_serialToolbar->setConfig(session.config);
    }
}

void MainWindow::createSession()
{
    const SessionActionCheck check = SessionActionFlow::canStart(SessionAction::Create, m_connected);
    if (!check.allowed) {
        showTransientStatus(check.statusMessage);
        return;
    }
    m_sessions.updateCurrentConfig(currentSerialConfig());
    m_sessions.create(currentSerialConfig());
    refreshSessionList();
    selectSession(m_sessions.currentRow());
    showTransientStatus(SessionActionFlow::successMessage(SessionAction::Create));
}

void MainWindow::duplicateSession()
{
    const SessionActionCheck check = SessionActionFlow::canStart(SessionAction::Duplicate, m_connected);
    if (!check.allowed) {
        showTransientStatus(check.statusMessage);
        return;
    }
    m_sessions.updateCurrentConfig(currentSerialConfig());
    m_sessions.duplicateCurrent();
    refreshSessionList();
    selectSession(m_sessions.currentRow());
    showTransientStatus(SessionActionFlow::successMessage(SessionAction::Duplicate));
}

void MainWindow::renameCurrentSession()
{
    const SessionActionCheck check = SessionActionFlow::canStart(SessionAction::Rename, m_connected);
    if (!check.allowed) {
        showTransientStatus(check.statusMessage);
        return;
    }
    bool ok = false;
    const QString name = QInputDialog::getText(this,
                                              latin1("Rename session"),
                                              latin1("Session name"),
                                              QLineEdit::Normal,
                                              m_sessions.current().name,
                                              &ok);
    if (!ok || !m_sessions.renameCurrent(name)) {
        return;
    }
    refreshSessionList();
    m_sessionStore.saveNow();
    showTransientStatus(SessionActionFlow::successMessage(SessionAction::Rename));
}

void MainWindow::deleteCurrentSession()
{
    const SessionActionCheck check = SessionActionFlow::canStart(SessionAction::Delete, m_connected);
    if (!check.allowed) {
        showTransientStatus(check.statusMessage);
        return;
    }
    const QString name = m_sessions.current().name;
    if (!m_sessions.removeCurrent()) {
        showTransientStatus(SessionActionFlow::deleteBlockedMessage());
        return;
    }
    refreshSessionList();
    selectSession(m_sessions.currentRow());
    showTransientStatus(SessionActionFlow::successMessage(SessionAction::Delete, name));
}

void MainWindow::setConnected(bool connected)
{
    if (connected) {
        if (!openSerial()) {
            if (m_sendPanel) {
                m_sendPanel->setConnected(false);
            }
            return;
        }
    } else {
        closeSerial();
    }
    m_connected = connected;
    updateConnectButton();
    updateSerialControlsState();
    refreshSessionList();
    updateStatus();
    if (m_sendPanel) {
        m_sendPanel->setConnected(connected);
    }
    if (m_terminalPanel) {
        m_terminalPanel->setConnectionStatus(connected, selectedPortName());
    }
    appendEntry(connected ? LogLevel::Info : LogLevel::Warn,
                ConnectionUiState::connectionLogMessage(connected, selectedPortName()));
}

bool MainWindow::openSerial()
{
    if (m_serial.isOpen()) {
        return true;
    }
    const SerialConfig config = currentSerialConfig();
    const SerialOpenCheck check = SerialConnectionFlow::validateOpenRequest(config);
    if (!check.ok) {
        QMessageBox::warning(this, check.warningTitle, check.warningMessage);
        appendEntry(LogLevel::Warn, check.logMessage);
        return false;
    }
    if (!m_serial.open(config)) {
        const SerialOpenCheck failure = SerialConnectionFlow::openFailure(config.portName, m_serial.errorString());
        QMessageBox::warning(this, failure.warningTitle, failure.warningMessage);
        appendEntry(LogLevel::Error, failure.logMessage);
        return false;
    }
    m_runtimeSeconds = 0;
    m_runtimeTimer->start(1000);
    if (m_serialToolbar && m_serialToolbar->dtrChecked() && !m_serial.setDataTerminalReady(true)) {
        appendEntry(LogLevel::Warn, LineStateFlow::feedback(SerialLine::Dtr, true, m_serial.errorString()).failureLogMessage);
    }
    if (m_serialToolbar && m_serialToolbar->rtsChecked() && !m_serial.setRequestToSend(true)) {
        appendEntry(LogLevel::Warn, LineStateFlow::feedback(SerialLine::Rts, true, m_serial.errorString()).failureLogMessage);
    }
    return true;
}

void MainWindow::closeSerial()
{
    m_runtimeTimer->stop();
    if (m_fileTransfer.isActive()) {
        m_fileTransfer.cancel();
    }
    if (m_serial.isOpen()) {
        m_serial.close();
    }
}

void MainWindow::readSerialData(const QByteArray &bytes)
{
    if (bytes.isEmpty()) {
        return;
    }
    appendEntry(LogLevel::Data, ByteFormat::visibleText(bytes), bytes);
}

QString MainWindow::selectedPortName() const
{
    return m_serialToolbar ? m_serialToolbar->selectedPortName() : QString();
}

SerialConfig MainWindow::currentSerialConfig() const
{
    return m_serialToolbar ? m_serialToolbar->currentConfig() : SerialConfig();
}

void MainWindow::updateCurrentSessionProfile()
{
    m_sessions.updateCurrentConfig(currentSerialConfig());
    refreshSessionList();
    m_sessionStore.scheduleSave();
}

void MainWindow::openSettings()
{
    SettingsDialog dialog(m_settings.data(), this);
    if (dialog.exec() == QDialog::Accepted) {
        setSettingsData(dialog.settings());
    }
}

void MainWindow::setSettingsData(const AppSettingsData &settings)
{
    if (m_settings.setData(settings)) {
        applySettings(m_settings.data());
    }
}

void MainWindow::applySettings(const AppSettingsData &settings)
{
    qApp->setStyleSheet(m_settings.styleSheet());
    m_terminalDocument.setMaxEntries(settings.maxTerminalEntries);
    const QFont terminalFont = m_settings.terminalFont();
    if (m_terminalPanel) {
        m_terminalPanel->setTerminalFont(terminalFont);
        m_terminalPanel->applyDisplaySettings(settings.autoScroll,
                                              settings.showTimestamp,
                                              settings.wrapLines,
                                              settings.receiveHex);
    }

    m_logPathSetting = settings.logPath;
    if (m_logPanel) {
        m_logPanel->setPath(settings.logPath);
        m_logPanel->setLoggingEnabled(settings.saveLog);
    }
    m_logWriter.setPath(settings.logPath);
    m_logWriter.setEnabled(settings.saveLog);
    if (m_sendPanel) m_sendPanel->applySettings(settings);
    renderTerminal();
    renderHexView();
}

void MainWindow::appendEntry(LogLevel level, const QString &text, const QByteArray &bytes, bool outbound)
{
    const LogEntry &entry = m_terminalDocument.append(level, text, bytes, outbound);
    m_logWriter.writeEntry(entry);
    scheduleRender();
}

void MainWindow::scheduleRender()
{
    if (m_displayPaused) {
        updateStatus();
        return;
    }
    if (!m_renderTimer || m_renderTimer->isActive()) {
        return;
    }
    m_renderTimer->start(33);
}

void MainWindow::renderTerminal()
{
    if (!m_terminalPanel) {
        return;
    }
    TerminalRenderOptions options;
    options.searchText = m_terminalPanel->searchText();
    options.showHex = m_terminalPanel->receiveHexEnabled();
    options.showTimestamp = m_terminalPanel->timestampEnabled();
    options.showInfo = m_terminalPanel->levelVisible(LogLevel::Info);
    options.showDebug = m_terminalPanel->levelVisible(LogLevel::Debug);
    options.showData = m_terminalPanel->levelVisible(LogLevel::Data);
    options.showWarn = m_terminalPanel->levelVisible(LogLevel::Warn);
    options.showError = m_terminalPanel->levelVisible(LogLevel::Error);
    options.showTx = m_terminalPanel->levelVisible(LogLevel::Tx);
    options.inboundColor = terminalTextColor(m_settings.data().theme);
    const bool autoScroll = m_terminalPanel->autoScrollEnabled();
    m_terminalPanel->setTerminalHtml(TerminalRenderer::terminalHtml(m_terminalDocument, options));
    if (autoScroll) {
        m_terminalPanel->scrollTerminalToEnd();
    }
}

void MainWindow::renderHexView()
{
    if (!m_inspectorVisible || !m_terminalPanel) {
        return;
    }
    const TerminalPanel::InspectorPage page = m_terminalPanel->activeInspectorPage();
    InspectorRenderPage rendererPage = InspectorRenderPage::Hex;
    switch (page) {
    case TerminalPanel::HexPage:
        rendererPage = InspectorRenderPage::Hex;
        break;
    case TerminalPanel::BinaryPage:
        rendererPage = InspectorRenderPage::Binary;
        break;
    case TerminalPanel::StructurePage:
        rendererPage = InspectorRenderPage::Structure;
        break;
    }
    const bool renderHex = rendererPage == InspectorRenderPage::Hex;
    const bool renderBinary = rendererPage == InspectorRenderPage::Binary;
    const bool renderStructure = rendererPage == InspectorRenderPage::Structure;
    const InspectorRenderResult result = TerminalRenderer::inspectorText(m_terminalDocument, rendererPage, kInspectorByteLimit);
    if (renderHex) {
        m_terminalPanel->setHexText(result.hex);
    }
    if (renderBinary) {
        m_terminalPanel->setBinaryText(result.binary);
    }
    if (renderStructure) {
        m_terminalPanel->setStructureText(result.structure);
    }
}

void MainWindow::updateStatus()
{
    const ConnectionStatusText text = ConnectionUiState::statusText(m_sessions,
                                                                    m_connected,
                                                                    m_displayPaused,
                                                                    selectedPortName(),
                                                                    m_terminalDocument.rxBytes(),
                                                                    m_terminalDocument.txBytes(),
                                                                    m_serial.pendingWriteBytes(),
                                                                    m_runtimeSeconds);
    if (m_statusPanel) {
        m_statusPanel->setLeftText(text.left);
        m_statusPanel->setRightText(text.right);
    }
}

void MainWindow::syncDisplaySettings()
{
    if (!m_terminalPanel) {
        return;
    }
    AppSettingsData data = m_settings.data();
    bool changed = false;
    const auto assign = [&changed](bool &field, bool value) {
        if (field != value) {
            field = value;
            changed = true;
        }
    };
    assign(data.autoScroll, m_terminalPanel->autoScrollEnabled());
    assign(data.showTimestamp, m_terminalPanel->timestampEnabled());
    assign(data.wrapLines, m_terminalPanel->wrapLinesEnabled());
    assign(data.receiveHex, m_terminalPanel->receiveHexEnabled());
    if (changed) {
        m_settings.setData(data);
    }
}

void MainWindow::updateConnectButton()
{
    if (m_serialToolbar) {
        m_serialToolbar->setConnected(m_connected);
    }
}

void MainWindow::updateSerialControlsState()
{
    const bool editable = ConnectionUiState::controlsEditable(m_connected);
    if (m_serialToolbar) {
        m_serialToolbar->setControlsEditable(editable);
    }
    if (m_sessionPanel) {
        m_sessionPanel->setActionsEnabled(editable);
    }
}

void MainWindow::applyLineStateChange(SerialLine line, bool enabled)
{
    const LineStateFeedback feedback = LineStateFlow::feedback(line, enabled);
    if (!m_connected) {
        updateCurrentSessionProfile();
        showTransientStatus(feedback.statusMessage);
        return;
    }

    const bool ok = line == SerialLine::Dtr
        ? m_serial.setDataTerminalReady(enabled)
        : m_serial.setRequestToSend(enabled);
    if (!ok) {
        if (m_serialToolbar) {
            if (line == SerialLine::Dtr) {
                m_serialToolbar->setDtrChecked(m_serial.dataTerminalReady());
            } else {
                m_serialToolbar->setRtsChecked(m_serial.requestToSend());
            }
        }
        updateCurrentSessionProfile();
        const LineStateFeedback failure = LineStateFlow::feedback(line, enabled, m_serial.errorString());
        appendEntry(LogLevel::Warn, failure.failureLogMessage);
        showTransientStatus(failure.failureLogMessage);
        return;
    }

    updateCurrentSessionProfile();
    appendEntry(LogLevel::Info, feedback.successLogMessage);
    showTransientStatus(feedback.successLogMessage);
}

void MainWindow::sendBytes(const QByteArray &payload, const QString &label, bool *accepted)
{
    if (!m_serial.isOpen()) {
        showTransientStatus(SerialWriteFlow::notOpen().statusMessage);
        return;
    }
    const qint64 written = m_serial.write(payload);
    if (written < 0) {
        const SerialWriteFeedback feedback = SerialWriteFlow::failure(m_serial.errorString());
        appendEntry(LogLevel::Error, feedback.errorLogMessage);
        showTransientStatus(feedback.errorLogMessage);
        return;
    }
    const SerialWriteFeedback feedback = SerialWriteFlow::accepted();
    if (accepted) {
        *accepted = feedback.accepted;
    }
    if (feedback.updateStatus) {
        updateStatus();
    }
    if (feedback.appendTxLog) {
        appendEntry(LogLevel::Tx, label, {}, true);
    }
}

void MainWindow::sendFile(const QString &path)
{
    if (!m_serial.isOpen()) {
        showTransientStatus(FileSendFlow::notOpenStatus());
        return;
    }
    QString error;
    const QFileInfo info(path);
    if (!m_fileTransfer.start(path, &error)) {
        const FileSendFailureFeedback feedback = FileSendFlow::startFailure(path, error);
        if (feedback.showStatus) {
            showTransientStatus(feedback.statusMessage);
        }
        if (feedback.showDialog) {
            QMessageBox::warning(this, feedback.dialogTitle, feedback.dialogMessage);
        }
        if (feedback.appendErrorLog) {
            appendEntry(LogLevel::Error, feedback.errorLogMessage);
        }
        return;
    }
    appendEntry(LogLevel::Tx, FileSendFlow::txLogMessage(info.fileName(), info.size()), {}, true);
    if (m_sendPanel) {
        m_sendPanel->addFileToQueue(path);
    }
    m_fileTransfer.pump();
    updateStatus();
}

void MainWindow::cancelFileTransfer()
{
    m_fileTransfer.cancel();
}

void MainWindow::updateFileTransferUi()
{
    if (!m_fileTransferPanel) {
        return;
    }
    if (!m_fileTransfer.isActive()) {
        m_fileTransferPanel->clearTransfer();
        return;
    }
    m_fileTransferPanel->setTransfer(m_fileTransfer.fileName(), m_fileTransfer.queuedBytes(), m_fileTransfer.totalBytes());
}

void MainWindow::exportTerminal()
{
    const TerminalExportCheck check = TerminalActionFlow::exportCheck(m_terminalDocument.entries().size());
    if (!check.allowed) {
        showTransientStatus(check.statusMessage);
        return;
    }
    const QString path = QFileDialog::getSaveFileName(this, latin1("Export terminal"), QDir::home().filePath(latin1("nekocom-terminal.txt")), latin1("Text files (*.txt);;All files (*)"));
    if (path.isEmpty()) {
        return;
    }
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        const TerminalExportFailure failure = TerminalActionFlow::exportFailure(path, file.errorString());
        QMessageBox::warning(this, failure.dialogTitle, failure.dialogMessage);
        appendEntry(LogLevel::Error, failure.errorLogMessage);
        return;
    }
    QTextStream stream(&file);
    m_terminalDocument.writeText(stream);
    showTransientStatus(TerminalActionFlow::exportSuccessMessage());
}

void MainWindow::copyTerminalSelection()
{
    const QString text = m_terminalPanel ? m_terminalPanel->selectedText() : QString();
    const TerminalCopyFeedback feedback = TerminalActionFlow::copyFeedback(TerminalCopyAction::Selection, text);
    if (!feedback.copy) {
        showTransientStatus(feedback.statusMessage);
        return;
    }
    QApplication::clipboard()->setText(text);
    showTransientStatus(feedback.statusMessage);
}

void MainWindow::copyTerminalText()
{
    const QString text = m_terminalDocument.plainText(true);
    const TerminalCopyFeedback feedback = TerminalActionFlow::copyFeedback(TerminalCopyAction::Text, text);
    if (!feedback.copy) {
        showTransientStatus(feedback.statusMessage);
        return;
    }
    QApplication::clipboard()->setText(text);
    showTransientStatus(feedback.statusMessage);
}

void MainWindow::copyTerminalTxHex()
{
    const QString text = m_terminalDocument.txHexText();
    const TerminalCopyFeedback feedback = TerminalActionFlow::copyFeedback(TerminalCopyAction::TxHex, text);
    if (!feedback.copy) {
        showTransientStatus(feedback.statusMessage);
        return;
    }
    QApplication::clipboard()->setText(text);
    showTransientStatus(feedback.statusMessage);
}

void MainWindow::copyTerminalHex(bool receivedOnly)
{
    const QString text = m_terminalDocument.hexText(receivedOnly);
    const TerminalCopyFeedback feedback = TerminalActionFlow::copyFeedback(receivedOnly ? TerminalCopyAction::RxHex : TerminalCopyAction::AllHex, text);
    if (!feedback.copy) {
        showTransientStatus(feedback.statusMessage);
        return;
    }
    QApplication::clipboard()->setText(text);
    showTransientStatus(feedback.statusMessage);
}

void MainWindow::clearTerminal()
{
    m_terminalDocument.clear();
    renderTerminal();
    renderHexView();
    updateStatus();
    showTransientStatus(TerminalActionFlow::clearMessage());
}

void MainWindow::resetFilters()
{
    if (m_terminalPanel) {
        m_terminalPanel->resetFilters();
    }
    renderTerminal();
    showTransientStatus(TerminalActionFlow::filtersResetMessage());
}

void MainWindow::showTransientStatus(const QString &message)
{
    if (m_statusPanel) {
        m_statusPanel->showMessage(message);
    }
}
