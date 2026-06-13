#include "SendPanel.h"

#include "BoundedTextList.h"
#include "RecentFileQueue.h"
#include "SendPayloadBuilder.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QKeyEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QGridLayout>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QTextEdit>
#include <QTextCursor>
#include <QTimer>
#include <QVBoxLayout>
#include "StringUtils.h"

namespace {
constexpr int kMaxQueuedFiles = 24;
constexpr int kMaxDirectPayloadBytes = 1024 * 1024;

}

SendPanel::SendPanel(const AppSettingsData &settings, QWidget *parent)
    : QWidget(parent)
    , m_repeatTimer(new QTimer(this))
{
    buildUi(settings);
    connect(m_repeatTimer, &QTimer::timeout, this, [this]() {
        sendInput(false);
    });
}

void SendPanel::setConnected(bool connected)
{
    m_connected = connected;
    updateInputState();
}

void SendPanel::focusInput()
{
    if (m_inputEdit) {
        m_inputEdit->setFocus();
    }
}

void SendPanel::applySettings(const AppSettingsData &settings)
{
    m_lineEndingCombo->setCurrentIndex(SendPayloadBuilder::lineEndingIndex(SendPayloadBuilder::lineEndingFromSetting(settings.defaultLineEnding)));
    m_repeatSpin->setValue(settings.repeatIntervalMs);
}

void SendPanel::addFileToQueue(const QString &path)
{
    addFilesToQueue({path}, false);
}

void SendPanel::setHistory(const QStringList &history)
{
    m_history = BoundedTextList::normalize(history, 50);
    renderHistory();
}

QStringList SendPanel::history() const
{
    return m_history;
}

void SendPanel::setMacros(const QStringList &macros)
{
    m_macros = BoundedTextList::normalize(macros, 24);
    renderMacros(m_macros.isEmpty() ? -1 : 0);
}

void SendPanel::setSendRequestedCallback(void *context, SendRequestedCallback callback)
{
    m_sendRequestedContext = context;
    m_sendRequestedCallback = callback;
}

void SendPanel::setSendFileRequestedCallback(void *context, TextCallback callback)
{
    m_sendFileRequestedContext = context;
    m_sendFileRequestedCallback = callback;
}

void SendPanel::setStatusMessageCallback(void *context, TextCallback callback)
{
    m_statusMessageContext = context;
    m_statusMessageCallback = callback;
}

void SendPanel::setHistoryChangedCallback(void *context, ListCallback callback)
{
    m_historyChangedContext = context;
    m_historyChangedCallback = callback;
}

void SendPanel::setMacrosChangedCallback(void *context, ListCallback callback)
{
    m_macrosChangedContext = context;
    m_macrosChangedCallback = callback;
}

QStringList SendPanel::macros() const
{
    return m_macros;
}

bool SendPanel::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_inputEdit && event->type() == QEvent::KeyPress) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        const bool isEnter = keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter;
        if (isEnter && keyEvent->modifiers().testFlag(Qt::ControlModifier)) {
            sendCurrentInput();
            return true;
        }
        if (keyEvent->modifiers().testFlag(Qt::ControlModifier) && keyEvent->key() == Qt::Key_Up) {
            return recallHistory(1);
        }
        if (keyEvent->modifiers().testFlag(Qt::ControlModifier) && keyEvent->key() == Qt::Key_Down) {
            return recallHistory(-1);
        }
    }
    return QWidget::eventFilter(watched, event);
}

void SendPanel::buildUi(const AppSettingsData &settings)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_tabs = new QTabWidget;
    m_tabs->setDocumentMode(true);

    auto *inputTab = new QWidget;
    auto *inputLayout = new QVBoxLayout(inputTab);
    inputLayout->setContentsMargins(8, 8, 8, 8);
    inputLayout->setSpacing(10);

    m_inputEdit = new QTextEdit;
    m_inputEdit->setPlaceholderText(latin1("Type your command here..."));
    m_inputEdit->setMinimumHeight(160);
    m_inputEdit->setMaximumHeight(320);
    m_inputEdit->installEventFilter(this);
    inputLayout->addWidget(m_inputEdit);

    // Compact action bar: mode | ending | payload info | SEND button
    auto *actionBar = new QHBoxLayout;
    actionBar->setSpacing(6);
    m_textModeRadio = new QRadioButton(latin1("Text"));
    m_hexModeRadio = new QRadioButton(latin1("Hex"));
    m_textModeRadio->setChecked(true);
    actionBar->addWidget(m_textModeRadio);
    actionBar->addWidget(m_hexModeRadio);
    auto *endingLabel = new QLabel(latin1("Ending"));
    endingLabel->setProperty("t", "m");
    actionBar->addWidget(endingLabel);
    m_lineEndingCombo = new QComboBox;
    m_lineEndingCombo->setMinimumWidth(100);
    m_lineEndingCombo->addItems({
        SendPayloadBuilder::lineEndingLabel(SendLineEnding::Crlf),
        SendPayloadBuilder::lineEndingLabel(SendLineEnding::Lf),
        SendPayloadBuilder::lineEndingLabel(SendLineEnding::Cr),
        SendPayloadBuilder::lineEndingLabel(SendLineEnding::None),
    });
    actionBar->addWidget(m_lineEndingCombo);
    m_payloadInfoLabel = new QLabel;
    m_payloadInfoLabel->setProperty("t", "m");
    m_payloadInfoLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    actionBar->addWidget(m_payloadInfoLabel, 1);
    m_sendButton = new QPushButton(latin1("Send"));
    m_sendButton->setObjectName(latin1("pri"));
    m_sendButton->setToolTip(latin1("Send current input (Ctrl+Enter)"));
    m_sendButton->setMinimumWidth(80);
    actionBar->addWidget(m_sendButton);
    inputLayout->addLayout(actionBar);

    // Secondary controls row: macro quick-select | repeat | file buttons
    auto *secondaryRow = new QHBoxLayout;
    secondaryRow->setSpacing(4);
    auto *macroLabel = new QLabel(latin1("Macro"));
    macroLabel->setProperty("t", "m");
    secondaryRow->addWidget(macroLabel);
    m_macroCombo = new QComboBox;
    m_macroCombo->setMinimumWidth(80);
    m_macroCombo->setMaximumWidth(120);
    m_macroCombo->setToolTip(latin1("Quick-select a macro to load into input"));
    secondaryRow->addWidget(m_macroCombo);
    m_repeatCheck = new QCheckBox(latin1("Repeat"));
    m_repeatSpin = new QSpinBox;
    m_repeatSpin->setRange(50, 60000);
    m_repeatSpin->setSuffix(latin1(" ms"));
    m_repeatSpin->setEnabled(false);
    m_repeatSpin->setFixedWidth(80);
    secondaryRow->addWidget(m_repeatCheck);
    secondaryRow->addWidget(m_repeatSpin);
    secondaryRow->addStretch(1);
    m_queueFileButton = new QPushButton(latin1("Queue"));
    m_queueFileButton->setToolTip(latin1("Choose files now and send them later from the Files tab"));
    m_sendFileButton = new QPushButton(latin1("Send file"));
    m_sendFileButton->setToolTip(latin1("Choose a file and start transfer"));
    secondaryRow->addWidget(m_queueFileButton);
    secondaryRow->addWidget(m_sendFileButton);
    inputLayout->addLayout(secondaryRow);

    m_inputStatusLabel = new QLabel;
    m_inputStatusLabel->setProperty("t", "m");
    m_inputStatusLabel->setWordWrap(true);
    m_inputStatusLabel->setMinimumHeight(20);
    inputLayout->addWidget(m_inputStatusLabel);

    m_queueSummaryLabel = new QLabel;
    m_queueSummaryLabel->setProperty("t", "m");
    m_queueSummaryLabel->setWordWrap(true);
    m_queueSummaryLabel->setMinimumHeight(24);
    inputLayout->addWidget(m_queueSummaryLabel);
    inputLayout->addStretch(1);
    m_inputTabIndex = m_tabs->addTab(inputTab, latin1("Input"));

    auto *macrosTab = new QWidget;
    auto *macrosLayout = new QVBoxLayout(macrosTab);
    macrosLayout->setContentsMargins(8, 8, 8, 8);
    macrosLayout->setSpacing(8);
    auto *macroToolbar = new QHBoxLayout;
    m_saveMacroButton = new QPushButton(latin1("Save input"));
    m_removeMacroButton = new QPushButton(latin1("Remove"));
    macroToolbar->addWidget(m_saveMacroButton);
    macroToolbar->addWidget(m_removeMacroButton);
    macrosLayout->addLayout(macroToolbar);
    m_macroList = new QListWidget;
    macrosLayout->addWidget(m_macroList);
    auto *macroActionRow = new QHBoxLayout;
    m_loadMacroButton = new QPushButton(latin1("Load"));
    m_sendMacroButton = new QPushButton(latin1("Send"));
    m_sendMacroButton->setObjectName(latin1("pri"));
    macroActionRow->addWidget(m_loadMacroButton);
    macroActionRow->addWidget(m_sendMacroButton);
    macrosLayout->addLayout(macroActionRow);
    m_macrosTabIndex = m_tabs->addTab(macrosTab, latin1("Macros"));

    auto *historyTab = new QWidget;
    auto *historyLayout = new QVBoxLayout(historyTab);
    historyLayout->setContentsMargins(8, 8, 8, 8);
    historyLayout->setSpacing(8);
    auto *historyToolbar = new QHBoxLayout;
    m_loadHistoryButton = new QPushButton(latin1("Load"));
    m_sendHistoryButton = new QPushButton(latin1("Send"));
    m_sendHistoryButton->setObjectName(latin1("pri"));
    m_removeHistoryButton = new QPushButton(latin1("Remove"));
    auto *clearHistoryButton = new QPushButton(latin1("Clear history"));
    historyToolbar->addWidget(m_loadHistoryButton);
    historyToolbar->addWidget(m_sendHistoryButton);
    historyToolbar->addWidget(m_removeHistoryButton);
    historyToolbar->addWidget(clearHistoryButton);
    historyLayout->addLayout(historyToolbar);
    m_historyList = new QListWidget;
    historyLayout->addWidget(m_historyList);
    m_historyTabIndex = m_tabs->addTab(historyTab, latin1("History"));

    auto *filesTab = new QWidget;
    auto *filesLayout = new QVBoxLayout(filesTab);
    filesLayout->setContentsMargins(8, 8, 8, 8);
    filesLayout->setSpacing(8);
    auto *fileToolbar = new QHBoxLayout;
    m_addQueuedFileButton = new QPushButton(latin1("Add file..."));
    m_sendQueuedFileButton = new QPushButton(latin1("Send selected"));
    m_sendQueuedFileButton->setObjectName(latin1("pri"));
    m_removeQueuedFileButton = new QPushButton(latin1("Remove"));
    m_clearQueuedFileButton = new QPushButton(latin1("Clear"));
    fileToolbar->addWidget(m_addQueuedFileButton);
    fileToolbar->addWidget(m_sendQueuedFileButton);
    fileToolbar->addWidget(m_removeQueuedFileButton);
    fileToolbar->addWidget(m_clearQueuedFileButton);
    filesLayout->addLayout(fileToolbar);
    m_filesList = new QListWidget;
    filesLayout->addWidget(m_filesList);
    m_fileQueueStatusLabel = new QLabel;
    m_fileQueueStatusLabel->setProperty("t", "m");
    m_fileQueueStatusLabel->setWordWrap(true);
    m_fileQueueStatusLabel->setMinimumHeight(34);
    filesLayout->addWidget(m_fileQueueStatusLabel);
    m_filesTabIndex = m_tabs->addTab(filesTab, latin1("Files"));

    layout->addWidget(m_tabs);
    applySettings(settings);

    connect(m_sendButton, &QPushButton::clicked, this, &SendPanel::sendCurrentInput);
    connect(m_inputEdit, &QTextEdit::textChanged, this, [this]() {
        if (!m_recallingHistory) {
            m_historyCursor = -1;
            m_historyDraft.clear();
        }
        updateInputState();
    });
    connect(m_textModeRadio, &QRadioButton::toggled, this, [this]() {
        updateInputState();
    });
    connect(m_lineEndingCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, [this]() {
        updateInputState();
    });
    connect(m_repeatCheck, &QCheckBox::toggled, this, [this](bool enabled) {
        m_repeatSpin->setEnabled(enabled);
        if (!enabled) {
            m_repeatTimer->stop();
        }
        updateInputState();
    });
    connect(m_repeatSpin, qOverload<int>(&QSpinBox::valueChanged), this, [this](int interval) {
        if (m_repeatTimer->isActive()) {
            m_repeatTimer->start(interval);
        }
        updateInputState();
    });
    connect(m_queueFileButton, &QPushButton::clicked, this, &SendPanel::chooseFilesForQueue);
    connect(m_sendFileButton, &QPushButton::clicked, this, [this]() {
        if (!m_connected) {
            notifyStatusMessage(latin1("Connect before sending files"));
            return;
        }
        const QString path = QFileDialog::getOpenFileName(this, latin1("Select file to send"));
        if (!path.isEmpty()) {
            notifySendFileRequested(path);
        }
    });
    connect(m_macroCombo, qOverload<int>(&QComboBox::activated), this, [this](int index) {
        if (index >= 0 && index < m_macros.size()) {
            loadMacro(m_macros.at(index));
        }
    });
    connect(m_saveMacroButton, &QPushButton::clicked, this, &SendPanel::saveCurrentInputAsMacro);
    connect(m_removeMacroButton, &QPushButton::clicked, this, &SendPanel::removeSelectedMacro);
    connect(m_loadMacroButton, &QPushButton::clicked, this, &SendPanel::loadSelectedMacro);
    connect(m_sendMacroButton, &QPushButton::clicked, this, &SendPanel::sendSelectedMacro);
    connect(m_macroList, &QListWidget::currentItemChanged, this, [this]() {
        updateMacroActions();
    });
    connect(m_macroList, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *item) {
        if (item) {
            loadMacro(item->text());
        }
    });
    connect(m_loadHistoryButton, &QPushButton::clicked, this, &SendPanel::loadSelectedHistory);
    connect(m_sendHistoryButton, &QPushButton::clicked, this, &SendPanel::sendSelectedHistory);
    connect(m_removeHistoryButton, &QPushButton::clicked, this, &SendPanel::removeSelectedHistory);
    connect(clearHistoryButton, &QPushButton::clicked, this, [this]() {
        m_history.clear();
        renderHistory();
        notifyHistoryChanged(history());
        notifyStatusMessage(latin1("History cleared"));
    });
    connect(m_historyList, &QListWidget::currentItemChanged, this, [this]() {
        updateHistoryActions();
    });
    connect(m_historyList, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *item) {
        if (item) {
            loadSelectedHistory();
        }
    });
    connect(m_sendQueuedFileButton, &QPushButton::clicked, this, &SendPanel::sendSelectedFile);
    connect(m_addQueuedFileButton, &QPushButton::clicked, this, &SendPanel::chooseFilesForQueue);
    connect(m_removeQueuedFileButton, &QPushButton::clicked, this, &SendPanel::removeSelectedFile);
    connect(m_clearQueuedFileButton, &QPushButton::clicked, this, &SendPanel::clearFileQueue);
    connect(m_filesList, &QListWidget::currentItemChanged, this, [this]() {
        updateFileActions();
    });
    connect(m_filesList, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *item) {
        if (!m_connected) {
            notifyStatusMessage(latin1("Connect before sending files"));
            return;
        }
        const QString path = item->data(Qt::UserRole).toString();
        if (!path.isEmpty()) {
            notifySendFileRequested(path);
        }
    });
    updateInputState();
    updateTabLabels();
    updateFileQueueStatus();
}

void SendPanel::updateInputState()
{
    m_lineEndingCombo->setEnabled(m_textModeRadio->isChecked());
    const QString raw = m_inputEdit->toPlainText();
    m_inputHasText = !raw.trimmed().isEmpty();
    SendPayloadRequest request;
    request.raw = raw;
    request.mode = m_textModeRadio->isChecked() ? SendInputMode::Text : SendInputMode::Hex;
    request.lineEnding = SendPayloadBuilder::lineEndingFromIndex(m_lineEndingCombo->currentIndex());
    request.maxBytes = kMaxDirectPayloadBytes;
    const SendPayloadResult payload = SendPayloadBuilder::build(request);
    const bool showError = !raw.isEmpty() && !payload.ok;
    updatePayloadInfoLabel(showError ? payload.error : payload.displayText, showError);
    updateInputStatusLabel(payload, showError);

    m_sendButton->setEnabled(m_connected && payload.ok && !payload.payload.isEmpty());
    if (!m_connected || payload.payload.isEmpty()) {
        m_repeatTimer->stop();
    }
    updateMacroActions();
    updateHistoryActions();
    updateFileActions();
}

void SendPanel::updateMacroActions()
{
    const bool hasSelection = m_macroList && m_macroList->currentItem();
    if (m_saveMacroButton) {
        m_saveMacroButton->setEnabled(m_inputHasText);
    }
    if (m_loadMacroButton) {
        m_loadMacroButton->setEnabled(hasSelection);
    }
    if (m_sendMacroButton) {
        m_sendMacroButton->setEnabled(m_connected && hasSelection);
    }
    if (m_removeMacroButton) {
        m_removeMacroButton->setEnabled(hasSelection);
    }
}

void SendPanel::updateHistoryActions()
{
    const bool hasSelection = m_historyList && m_historyList->currentItem();
    if (m_loadHistoryButton) {
        m_loadHistoryButton->setEnabled(hasSelection);
    }
    if (m_sendHistoryButton) {
        m_sendHistoryButton->setEnabled(m_connected && hasSelection);
    }
    if (m_removeHistoryButton) {
        m_removeHistoryButton->setEnabled(hasSelection);
    }
}

void SendPanel::updateFileActions()
{
    const bool hasSelection = m_filesList && m_filesList->currentItem();
    if (m_addQueuedFileButton) {
        m_addQueuedFileButton->setEnabled(true);
    }
    if (m_sendFileButton) {
        m_sendFileButton->setEnabled(m_connected);
    }
    if (m_sendQueuedFileButton) {
        m_sendQueuedFileButton->setEnabled(m_connected && hasSelection);
    }
    if (m_removeQueuedFileButton) {
        m_removeQueuedFileButton->setEnabled(hasSelection);
    }
    if (m_clearQueuedFileButton) {
        m_clearQueuedFileButton->setEnabled(m_filesList && m_filesList->count() > 0);
    }
    updateFileQueueStatus();
}

void SendPanel::updateFileQueueStatus()
{
    const QString text = fileQueueStatusText();
    if (m_queueSummaryLabel && m_queueSummaryLabel->text() != text) {
        m_queueSummaryLabel->setText(text);
        m_queueSummaryLabel->setVisible(m_fileQueue.size() > 0 || !m_connected);
    }
    if (m_fileQueueStatusLabel && m_fileQueueStatusLabel->text() != text) {
        m_fileQueueStatusLabel->setText(text);
    }
}

void SendPanel::updateTabLabels()
{
    if (!m_tabs) {
        return;
    }
    if (m_inputTabIndex >= 0) {
        m_tabs->setTabText(m_inputTabIndex, latin1("Input"));
    }
    if (m_macrosTabIndex >= 0) {
        QString text = latin1("Macros");
        if (!m_macros.isEmpty()) {
            text += QLatin1String(" (");
            text += QString::number(m_macros.size());
            text += QLatin1Char(')');
        }
        m_tabs->setTabText(m_macrosTabIndex, text);
    }
    if (m_historyTabIndex >= 0) {
        QString text = latin1("History");
        if (!m_history.isEmpty()) {
            text += QLatin1String(" (");
            text += QString::number(m_history.size());
            text += QLatin1Char(')');
        }
        m_tabs->setTabText(m_historyTabIndex, text);
    }
    if (m_filesTabIndex >= 0) {
        QString text = latin1("Files");
        if (!m_fileQueue.isEmpty()) {
            text += QLatin1String(" (");
            text += QString::number(m_fileQueue.size());
            text += QLatin1Char(')');
        }
        m_tabs->setTabText(m_filesTabIndex, text);
    }
}

void SendPanel::renderHistory(int selectedRow)
{
    if (!m_historyList) {
        return;
    }
    m_historyList->clear();
    m_historyList->addItems(m_history);
    if (selectedRow >= 0 && selectedRow < m_historyList->count()) {
        m_historyList->setCurrentRow(selectedRow);
    }
    updateHistoryActions();
    updateTabLabels();
}

void SendPanel::renderMacros(int selectedRow)
{
    if (!m_macroList) {
        return;
    }
    m_macroList->clear();
    m_macroList->addItems(m_macros);
    if (selectedRow >= 0 && selectedRow < m_macroList->count()) {
        m_macroList->setCurrentRow(selectedRow);
    }
    if (m_macroCombo) {
        const int prev = m_macroCombo->currentIndex();
        m_macroCombo->clear();
        m_macroCombo->addItems(m_macros);
        if (prev >= 0 && prev < m_macroCombo->count()) {
            m_macroCombo->setCurrentIndex(prev);
        } else if (m_macroCombo->count() > 0) {
            m_macroCombo->setCurrentIndex(0);
        }
    }
    updateMacroActions();
    updateTabLabels();
}

void SendPanel::renderFileQueue(int selectedRow)
{
    if (!m_filesList) {
        return;
    }
    m_filesList->clear();
    for (const QString &path : m_fileQueue) {
        auto *item = new QListWidgetItem(QFileInfo(path).fileName());
        item->setData(Qt::UserRole, path);
        item->setToolTip(path);
        m_filesList->addItem(item);
    }
    if (selectedRow >= 0 && selectedRow < m_filesList->count()) {
        m_filesList->setCurrentRow(selectedRow);
    }
    updateFileActions();
    updateTabLabels();
    updateFileQueueStatus();
}

QString SendPanel::fileQueueStatusText() const
{
    QString text;
    const int count = m_fileQueue.size();
    if (count == 0) {
        text = latin1("No queued files; add files now, then send after connecting");
    } else {
        text = QString::number(count);
        text += count == 1 ? QLatin1String(" file queued") : QLatin1String(" files queued");
        if (!m_connected) {
            text += QLatin1String("; connect before sending");
        }
    }
    return text;
}

void SendPanel::updatePayloadInfoLabel(const QString &text, bool error)
{
    if (m_payloadInfoLabel->text() != text) {
        m_payloadInfoLabel->setText(text);
    }
    if (m_payloadInfoError == error) {
        return;
    }
    m_payloadInfoError = error;
    m_payloadInfoLabel->setProperty("t", error ? "e" : "m");
    m_payloadInfoLabel->style()->unpolish(m_payloadInfoLabel);
    m_payloadInfoLabel->style()->polish(m_payloadInfoLabel);
}

void SendPanel::updateInputStatusLabel(const SendPayloadResult &payload, bool showError)
{
    if (!m_inputStatusLabel) {
        return;
    }
    QString text;
    bool error = showError;
    if (showError) {
        text = payload.error;
    } else if (!m_connected) {
        text = latin1("Disconnected: commands are staged until a port is connected");
    } else if (payload.payload.isEmpty()) {
        text = latin1("Enter text, HEX bytes, or choose a line ending to send");
    } else if (m_repeatCheck && m_repeatCheck->isChecked()) {
        text = latin1("Repeat enabled every ");
        text += QString::number(m_repeatSpin->value());
        text += latin1(" ms");
    } else {
        text = latin1("Ready to send ");
        text += payload.displayText;
    }

    if (m_inputStatusLabel->text() != text) {
        m_inputStatusLabel->setText(text);
        m_inputStatusLabel->setVisible(!text.isEmpty());
    }
    const QString role = error ? latin1("e") : latin1("m");
    if (m_inputStatusLabel->property("t").toString() == role) {
        return;
    }
    m_inputStatusLabel->setProperty("t", role);
    m_inputStatusLabel->style()->unpolish(m_inputStatusLabel);
    m_inputStatusLabel->style()->polish(m_inputStatusLabel);
}

void SendPanel::rememberHistory(const QString &command)
{
    const QStringList updated = BoundedTextList::promote(m_history, command, 50);
    if (updated == m_history) {
        return;
    }
    m_history = updated;
    renderHistory();
    notifyHistoryChanged(history());
}

bool SendPanel::recallHistory(int direction)
{
    if (m_historyList->count() == 0) {
        return false;
    }
    if (m_historyCursor < 0) {
        if (direction < 0) {
            return false;
        }
        m_historyDraft = m_inputEdit->toPlainText();
        m_historyCursor = 0;
    } else {
        m_historyCursor += direction > 0 ? 1 : -1;
    }

    if (m_historyCursor < 0) {
        m_recallingHistory = true;
        m_inputEdit->setPlainText(m_historyDraft);
        m_recallingHistory = false;
        m_historyDraft.clear();
        return true;
    }
    if (m_historyCursor >= m_historyList->count()) {
        m_historyCursor = m_historyList->count() - 1;
        return true;
    }

    m_recallingHistory = true;
    m_inputEdit->setPlainText(m_historyList->item(m_historyCursor)->text());
    m_inputEdit->moveCursor(QTextCursor::End);
    m_recallingHistory = false;
    return true;
}

void SendPanel::sendCurrentInput()
{
    sendInput(true);
}

void SendPanel::sendInput(bool remember)
{
    sendText(m_inputEdit->toPlainText(), remember, remember && !m_repeatCheck->isChecked(), true);
}

bool SendPanel::sendText(const QString &raw, bool remember, bool clearInputAfterSend, bool allowRepeatStart)
{
    SendPayloadRequest request;
    request.raw = raw;
    request.mode = m_textModeRadio->isChecked() ? SendInputMode::Text : SendInputMode::Hex;
    request.lineEnding = SendPayloadBuilder::lineEndingFromIndex(m_lineEndingCombo->currentIndex());
    request.maxBytes = kMaxDirectPayloadBytes;
    const SendPayloadResult payload = SendPayloadBuilder::build(request);
    if (!payload.ok) {
        notifyStatusMessage(payload.error);
        return false;
    }
    if (payload.payload.isEmpty()) {
        return false;
    }
    bool accepted = false;
    notifySendRequested(payload.payload, payload.label, &accepted);
    if (!accepted) {
        if (m_repeatTimer->isActive()) {
            m_repeatTimer->stop();
        }
        return false;
    }
    if (allowRepeatStart && m_repeatCheck->isChecked() && m_connected && !m_repeatTimer->isActive()) {
        m_repeatTimer->start(m_repeatSpin->value());
    }
    if (remember) {
        rememberHistory(raw);
    }
    if (clearInputAfterSend) {
        m_inputEdit->clear();
    }
    if (remember) {
        m_historyCursor = -1;
        m_historyDraft.clear();
    }
    return true;
}

void SendPanel::saveCurrentInputAsMacro()
{
    const QString macro = m_inputEdit->toPlainText();
    if (macro.trimmed().isEmpty()) {
        notifyStatusMessage(latin1("Nothing to save as macro"));
        return;
    }
    m_macros = BoundedTextList::promote(m_macros, macro, 24);
    renderMacros(0);
    notifyMacrosChanged(macros());
    notifyStatusMessage(latin1("Macro saved"));
}

void SendPanel::removeSelectedMacro()
{
    const int row = m_macroList->currentRow();
    if (row < 0) {
        return;
    }
    m_macros = BoundedTextList::removeAt(m_macros, row);
    const int selectedRow = row < m_macros.size() ? row : m_macros.size() - 1;
    renderMacros(selectedRow);
    notifyMacrosChanged(macros());
    notifyStatusMessage(latin1("Macro removed"));
}

void SendPanel::loadSelectedMacro()
{
    QListWidgetItem *item = m_macroList->currentItem();
    if (!item) {
        return;
    }
    loadMacro(item->text());
}

void SendPanel::sendSelectedMacro()
{
    QListWidgetItem *item = m_macroList->currentItem();
    if (!item) {
        return;
    }
    sendText(item->text(), true, false, false);
}

void SendPanel::loadMacro(const QString &macro)
{
    m_inputEdit->setPlainText(macro);
    m_tabs->setCurrentIndex(0);
    notifyStatusMessage(latin1("Macro loaded into input"));
}

void SendPanel::loadSelectedHistory()
{
    QListWidgetItem *item = m_historyList ? m_historyList->currentItem() : nullptr;
    if (!item) {
        return;
    }
    m_inputEdit->setPlainText(item->text());
    m_tabs->setCurrentIndex(0);
    notifyStatusMessage(latin1("History loaded into input"));
}

void SendPanel::sendSelectedHistory()
{
    QListWidgetItem *item = m_historyList ? m_historyList->currentItem() : nullptr;
    if (!item) {
        return;
    }
    sendText(item->text(), true, false, false);
}

void SendPanel::removeSelectedHistory()
{
    const int row = m_historyList ? m_historyList->currentRow() : -1;
    if (row < 0) {
        return;
    }
    m_history = BoundedTextList::removeAt(m_history, row);
    const int selectedRow = row < m_history.size() ? row : m_history.size() - 1;
    renderHistory(selectedRow);
    notifyHistoryChanged(history());
    notifyStatusMessage(latin1("History item removed"));
}

void SendPanel::addFilesToQueue(const QStringList &paths, bool notify)
{
    if (paths.isEmpty()) {
        return;
    }
    QStringList updated = m_fileQueue;
    for (const QString &path : paths) {
        updated = RecentFileQueue::add(updated, path, kMaxQueuedFiles);
    }
    if (updated == m_fileQueue) {
        return;
    }
    m_fileQueue = updated;
    renderFileQueue(0);
    if (notify) {
        notifyStatusMessage(paths.size() == 1 ? latin1("File added to queue") : latin1("Files added to queue"));
    }
}

void SendPanel::chooseFilesForQueue()
{
    const QStringList paths = QFileDialog::getOpenFileNames(this, latin1("Add files to transfer queue"));
    addFilesToQueue(paths, true);
}

void SendPanel::sendSelectedFile()
{
    QListWidgetItem *item = m_filesList ? m_filesList->currentItem() : nullptr;
    if (!item) {
        return;
    }
    if (!m_connected) {
        notifyStatusMessage(latin1("Connect before sending files"));
        return;
    }
    const QString path = item->data(Qt::UserRole).toString();
    if (!path.isEmpty()) {
        notifySendFileRequested(path);
    }
}

void SendPanel::removeSelectedFile()
{
    const int row = m_filesList ? m_filesList->currentRow() : -1;
    const RecentFileQueue::RemoveResult result = RecentFileQueue::removeAt(m_fileQueue, row);
    if (!result.removed) {
        return;
    }
    m_fileQueue = result.files;
    renderFileQueue(result.nextRow);
    notifyStatusMessage(latin1("File removed from queue"));
}

void SendPanel::clearFileQueue()
{
    if (m_fileQueue.isEmpty()) {
        return;
    }
    m_fileQueue.clear();
    renderFileQueue(-1);
    notifyStatusMessage(latin1("File queue cleared"));
}

void SendPanel::notifySendRequested(const QByteArray &payload, const QString &label, bool *accepted)
{
    if (m_sendRequestedCallback) {
        m_sendRequestedCallback(m_sendRequestedContext, payload, label, accepted);
    }
}

void SendPanel::notifySendFileRequested(const QString &path)
{
    if (m_sendFileRequestedCallback) {
        m_sendFileRequestedCallback(m_sendFileRequestedContext, path);
    }
}

void SendPanel::notifyStatusMessage(const QString &message)
{
    if (m_statusMessageCallback) {
        m_statusMessageCallback(m_statusMessageContext, message);
    }
}

void SendPanel::notifyHistoryChanged(const QStringList &history)
{
    if (m_historyChangedCallback) {
        m_historyChangedCallback(m_historyChangedContext, history);
    }
}

void SendPanel::notifyMacrosChanged(const QStringList &macros)
{
    if (m_macrosChangedCallback) {
        m_macrosChangedCallback(m_macrosChangedContext, macros);
    }
}
