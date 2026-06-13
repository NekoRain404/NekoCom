#pragma once

#include <QObject>

class AppSettings;
class QTimer;
class SessionModel;

class SessionStore : public QObject
{
public:
    explicit SessionStore(AppSettings *settings, SessionModel *model, QObject *parent = nullptr);

    void load();
    void saveNow();
    void scheduleSave();
    void flush();
    bool savePending() const;

private:
    AppSettings *m_settings = nullptr;
    SessionModel *m_model = nullptr;
    QTimer *m_saveTimer = nullptr;
    bool m_savePending = false;
};
