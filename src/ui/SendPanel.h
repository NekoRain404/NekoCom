#pragma once

#include "AppSettings.h"

#include <QStringList>
#include <QWidget>

class QCheckBox;
class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;
class QRadioButton;
class QSpinBox;
class QTabWidget;
class QTextEdit;
class QTimer;
struct SendPayloadResult;

class SendPanel : public QWidget
{
public:
    using SendRequestedCallback = void (*)(void *context, const QByteArray &payload, const QString &label, bool *accepted);
    using TextCallback = void (*)(void *context, const QString &text);
    using ListCallback = void (*)(void *context, const QStringList &items);

    explicit SendPanel(const AppSettingsData &settings, QWidget *parent = nullptr);

    void setConnected(bool connected);
    void focusInput();
    void applySettings(const AppSettingsData &settings);
    void addFileToQueue(const QString &path);
    void setHistory(const QStringList &history);
    QStringList history() const;
    void setMacros(const QStringList &macros);
    QStringList macros() const;

    void setSendRequestedCallback(void *context, SendRequestedCallback callback);
    void setSendFileRequestedCallback(void *context, TextCallback callback);
    void setStatusMessageCallback(void *context, TextCallback callback);
    void setHistoryChangedCallback(void *context, ListCallback callback);
    void setMacrosChangedCallback(void *context, ListCallback callback);

private:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void buildUi(const AppSettingsData &settings);
    void updateInputState();
    void updateMacroActions();
    void updateHistoryActions();
    void updateFileActions();
    void updateFileQueueStatus();
    void updateTabLabels();
    void renderHistory(int selectedRow = -1);
    void renderMacros(int selectedRow);
    void renderFileQueue(int selectedRow);
    QString fileQueueStatusText() const;
    void updatePayloadInfoLabel(const QString &text, bool error);
    void updateInputStatusLabel(const SendPayloadResult &payload, bool showError);
    void rememberHistory(const QString &command);
    bool recallHistory(int direction);
    void sendCurrentInput();
    void sendInput(bool remember);
    bool sendText(const QString &raw, bool remember, bool clearInputAfterSend, bool allowRepeatStart);
    void saveCurrentInputAsMacro();
    void removeSelectedMacro();
    void loadSelectedMacro();
    void sendSelectedMacro();
    void loadMacro(const QString &macro);
    void loadSelectedHistory();
    void sendSelectedHistory();
    void removeSelectedHistory();
    void addFilesToQueue(const QStringList &paths, bool notify);
    void chooseFilesForQueue();
    void sendSelectedFile();
    void removeSelectedFile();
    void clearFileQueue();
    void notifySendRequested(const QByteArray &payload, const QString &label, bool *accepted);
    void notifySendFileRequested(const QString &path);
    void notifyStatusMessage(const QString &message);
    void notifyHistoryChanged(const QStringList &history);
    void notifyMacrosChanged(const QStringList &macros);

    bool m_connected = false;
    void *m_sendRequestedContext = nullptr;
    SendRequestedCallback m_sendRequestedCallback = nullptr;
    void *m_sendFileRequestedContext = nullptr;
    TextCallback m_sendFileRequestedCallback = nullptr;
    void *m_statusMessageContext = nullptr;
    TextCallback m_statusMessageCallback = nullptr;
    void *m_historyChangedContext = nullptr;
    ListCallback m_historyChangedCallback = nullptr;
    void *m_macrosChangedContext = nullptr;
    ListCallback m_macrosChangedCallback = nullptr;
    QTimer *m_repeatTimer = nullptr;
    QTabWidget *m_tabs = nullptr;
    QTextEdit *m_inputEdit = nullptr;
    QRadioButton *m_textModeRadio = nullptr;
    QRadioButton *m_hexModeRadio = nullptr;
    QLabel *m_payloadInfoLabel = nullptr;
    QLabel *m_inputStatusLabel = nullptr;
    QComboBox *m_lineEndingCombo = nullptr;
    QCheckBox *m_repeatCheck = nullptr;
    QSpinBox *m_repeatSpin = nullptr;
    QPushButton *m_sendButton = nullptr;
    QPushButton *m_queueFileButton = nullptr;
    QPushButton *m_sendFileButton = nullptr;
    QLabel *m_queueSummaryLabel = nullptr;
    QListWidget *m_macroList = nullptr;
    QComboBox *m_macroCombo = nullptr;
    QPushButton *m_saveMacroButton = nullptr;
    QPushButton *m_loadMacroButton = nullptr;
    QPushButton *m_sendMacroButton = nullptr;
    QPushButton *m_removeMacroButton = nullptr;
    QListWidget *m_historyList = nullptr;
    QPushButton *m_loadHistoryButton = nullptr;
    QPushButton *m_sendHistoryButton = nullptr;
    QPushButton *m_removeHistoryButton = nullptr;
    QListWidget *m_filesList = nullptr;
    QLabel *m_fileQueueStatusLabel = nullptr;
    QPushButton *m_addQueuedFileButton = nullptr;
    QPushButton *m_sendQueuedFileButton = nullptr;
    QPushButton *m_removeQueuedFileButton = nullptr;
    QPushButton *m_clearQueuedFileButton = nullptr;
    QStringList m_history;
    QStringList m_macros;
    QStringList m_fileQueue;
    int m_inputTabIndex = -1;
    int m_macrosTabIndex = -1;
    int m_historyTabIndex = -1;
    int m_filesTabIndex = -1;
    int m_historyCursor = -1;
    bool m_recallingHistory = false;
    bool m_payloadInfoError = false;
    bool m_inputHasText = false;
    QString m_historyDraft;
};
