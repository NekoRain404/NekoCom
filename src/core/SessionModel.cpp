#include "SessionModel.h"

#include <QtGlobal>
#include "StringUtils.h"

void SessionModel::seedDefaults()
{
    m_sessions = {
        {latin1("Session 1"), {QString(), 115200, 8, latin1("None"), latin1("1"), latin1("None"), false, false}},
    };
    m_currentRow = 0;
}

int SessionModel::count() const
{
    return m_sessions.size();
}

bool SessionModel::isValid(int row) const
{
    return row >= 0 && row < m_sessions.size();
}

int SessionModel::currentRow() const
{
    return m_currentRow;
}

const Session &SessionModel::current() const
{
    return m_sessions[m_currentRow];
}

Session SessionModel::sessionAt(int row) const
{
    return m_sessions.value(row);
}

QList<Session> SessionModel::sessions() const
{
    return m_sessions;
}

const QList<Session> &SessionModel::sessionList() const
{
    return m_sessions;
}

QString SessionModel::profileText(const Session &session) const
{
    QString text = QString::number(session.config.baudRate);
    text += QLatin1String("  ");
    text += QString::number(session.config.dataBits);
    text += QLatin1Char('-');
    text += session.config.parity.left(1);
    text += QLatin1Char('-');
    text += session.config.stopBits;
    return text;
}

QString SessionModel::currentProfileText() const
{
    return profileText(current());
}

void SessionModel::replaceAll(const QList<Session> &sessions, int currentRow)
{
    m_sessions = sessions;
    if (m_sessions.isEmpty()) {
        seedDefaults();
        return;
    }
    for (Session &session : m_sessions) {
        if (session.name.trimmed().isEmpty()) {
            session.name = latin1("Session");
        }
    }
    m_currentRow = qBound(0, currentRow, m_sessions.size() - 1);
}

void SessionModel::setCurrentRow(int row)
{
    if (!isValid(row)) {
        return;
    }
    m_currentRow = row;
}

void SessionModel::create(const SerialConfig &config)
{
    QString name = latin1("Session ");
    name += QString::number(m_sessions.size() + 1);
    m_sessions.append({name, config});
    m_currentRow = m_sessions.size() - 1;
}

void SessionModel::duplicateCurrent()
{
    if (!isValid(m_currentRow)) {
        return;
    }
    Session session = m_sessions[m_currentRow];
    session.name += QLatin1String(" Copy");
    m_sessions.insert(m_currentRow + 1, session);
    ++m_currentRow;
}

bool SessionModel::renameCurrent(const QString &name)
{
    if (!isValid(m_currentRow) || name.trimmed().isEmpty()) {
        return false;
    }
    m_sessions[m_currentRow].name = name.trimmed();
    return true;
}

bool SessionModel::removeCurrent()
{
    if (m_sessions.size() <= 1 || !isValid(m_currentRow)) {
        return false;
    }
    m_sessions.removeAt(m_currentRow);
    m_currentRow = qMin(m_currentRow, m_sessions.size() - 1);
    return true;
}

void SessionModel::updateCurrentConfig(const SerialConfig &config)
{
    if (!isValid(m_currentRow)) {
        return;
    }
    m_sessions[m_currentRow].config = config;
}
