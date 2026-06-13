#include "SessionStore.h"

#include "AppSettings.h"
#include "SessionModel.h"

#include <QTimer>

namespace {
constexpr int kSessionsSaveDelayMs = 300;
}

SessionStore::SessionStore(AppSettings *settings, SessionModel *model, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_model(model)
    , m_saveTimer(new QTimer(this))
{
    m_saveTimer->setSingleShot(true);
    connect(m_saveTimer, &QTimer::timeout, this, [this]() {
        flush();
    });
}

void SessionStore::load()
{
    if (!m_settings || !m_model) {
        return;
    }
    m_model->seedDefaults();
    const QList<SavedSession> savedSessions = m_settings->loadSessions();
    if (savedSessions.isEmpty()) {
        return;
    }
    QList<Session> sessions;
    for (const SavedSession &saved : savedSessions) {
        sessions.append({saved.name, saved.config});
    }
    m_model->replaceAll(sessions, m_settings->savedCurrentSessionRow());
}

void SessionStore::saveNow()
{
    if (!m_settings || !m_model) {
        return;
    }
    m_savePending = false;
    if (m_saveTimer) {
        m_saveTimer->stop();
    }
    QList<SavedSession> savedSessions;
    for (const Session &session : m_model->sessionList()) {
        savedSessions.append({session.name, session.config});
    }
    m_settings->saveSessions(savedSessions, m_model->currentRow());
}

void SessionStore::scheduleSave()
{
    m_savePending = true;
    if (m_saveTimer) {
        m_saveTimer->start(kSessionsSaveDelayMs);
    } else {
        saveNow();
    }
}

void SessionStore::flush()
{
    if (!m_savePending) {
        return;
    }
    saveNow();
}

bool SessionStore::savePending() const
{
    return m_savePending;
}
