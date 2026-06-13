#pragma once

#include <QFont>
#include <QList>
#include <QString>
#include <QStringList>

#include "SerialController.h"
#include "StringUtils.h"

struct AppSettingsData {
    QString theme = latin1("Dark");
    int uiScale = 100;
    QString terminalFontFamily = latin1("JetBrains Mono");
    int terminalFontSize = 15;
    bool autoScroll = true;
    bool showTimestamp = true;
    bool wrapLines = true;
    bool receiveHex = false;
    int maxTerminalEntries = 5000;
    QString defaultLineEnding = latin1("CR & LF (\\r\\n)");
    int repeatIntervalMs = 1000;
    bool saveLog = false;
    QString logPath;
};

inline bool operator==(const AppSettingsData &left, const AppSettingsData &right)
{
    return left.theme == right.theme
        && left.uiScale == right.uiScale
        && left.terminalFontFamily == right.terminalFontFamily
        && left.terminalFontSize == right.terminalFontSize
        && left.autoScroll == right.autoScroll
        && left.showTimestamp == right.showTimestamp
        && left.wrapLines == right.wrapLines
        && left.receiveHex == right.receiveHex
        && left.maxTerminalEntries == right.maxTerminalEntries
        && left.defaultLineEnding == right.defaultLineEnding
        && left.repeatIntervalMs == right.repeatIntervalMs
        && left.saveLog == right.saveLog
        && left.logPath == right.logPath;
}

inline bool operator!=(const AppSettingsData &left, const AppSettingsData &right)
{
    return !(left == right);
}

struct SavedSession {
    QString name;
    SerialConfig config;
};

class AppSettings
{
public:
    AppSettings();

    const AppSettingsData &data() const { return m_data; }
    bool setData(const AppSettingsData &data);
    bool load();
    void save() const;
    QList<SavedSession> loadSessions() const;
    void saveSessions(const QList<SavedSession> &sessions, int currentRow) const;
    int savedCurrentSessionRow() const;
    QStringList loadSendHistory() const;
    void saveSendHistory(const QStringList &history) const;
    QStringList loadMacros() const;
    void saveMacros(const QStringList &macros) const;

    QString styleSheet() const;
    QFont terminalFont() const;

private:
    AppSettingsData m_data;
};
