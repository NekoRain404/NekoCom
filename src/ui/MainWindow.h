#pragma once

#include "AppSettings.h"
#include "ConnectionUiState.h"
#include "FileTransferManager.h"
#include "FileSendFlow.h"
#include "LineStateFlow.h"
#include "LogSettingsFlow.h"
#include "LogWriter.h"
#include "SerialConnectionFlow.h"
#include "SerialController.h"
#include "SerialWriteFlow.h"
#include "SessionActionFlow.h"
#include "SessionModel.h"
#include "SessionStore.h"
#include "TerminalActionFlow.h"
#include "TerminalDocument.h"

#include <QMainWindow>

class QFrame;
class QLineEdit;
class FileTransferPanel;
class LogPanel;
class SendPanel;
class SerialToolbar;
class SessionPanel;
class StatusPanel;
class TerminalPanel;
class QTimer;
class QSplitter;

class MainWindow : public QMainWindow
{
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    void buildUi();
    QWidget *buildRightPane();

    void connectUi();
    bool refreshPorts();
    void refreshSessionList();
    void selectSession(int row, bool persist = true);
    void applySessionToControls(const Session &session);
    void createSession();
    void duplicateSession();
    void renameCurrentSession();
    void deleteCurrentSession();
    void setConnected(bool connected);
    bool openSerial();
    void closeSerial();
    void readSerialData(const QByteArray &bytes);
    QString selectedPortName() const;
    SerialConfig currentSerialConfig() const;
    void updateCurrentSessionProfile();
    void openSettings();
    void setSettingsData(const AppSettingsData &settings);
    void applySettings(const AppSettingsData &settings);
    void appendEntry(LogLevel level, const QString &text, const QByteArray &bytes = {}, bool outbound = false);
    void scheduleRender();
    void renderTerminal();
    void renderHexView();
    void updateStatus();
    void syncDisplaySettings();
    void updateConnectButton();
    void updateSerialControlsState();
    void applyLineStateChange(SerialLine line, bool enabled);
    void sendBytes(const QByteArray &payload, const QString &label, bool *accepted = nullptr);
    void sendFile(const QString &path);
    void cancelFileTransfer();
    void updateFileTransferUi();
    void exportTerminal();
    void copyTerminalSelection();
    void copyTerminalText();
    void copyTerminalTxHex();
    void copyTerminalHex(bool receivedOnly);
    void clearTerminal();
    void resetFilters();
    void showTransientStatus(const QString &message);

    TerminalDocument m_terminalDocument;
    AppSettings m_settings;
    SerialController m_serial;
    SessionModel m_sessions;
    SessionStore m_sessionStore;
    bool m_connected = false;
    bool m_displayPaused = false;
    bool m_inspectorVisible = false;
    FileTransferManager m_fileTransfer;
    LogWriter m_logWriter;
    QString m_logPathSetting;
    int m_runtimeSeconds = 0;

    SessionPanel *m_sessionPanel = nullptr;
    SerialToolbar *m_serialToolbar = nullptr;
    StatusPanel *m_statusPanel = nullptr;

    TerminalPanel *m_terminalPanel = nullptr;

    SendPanel *m_sendPanel = nullptr;
    FileTransferPanel *m_fileTransferPanel = nullptr;
    LogPanel *m_logPanel = nullptr;

    QSplitter *m_splitter = nullptr;
    bool m_rightPaneVisible = true;
    QTimer *m_runtimeTimer = nullptr;
    QTimer *m_renderTimer = nullptr;
};
