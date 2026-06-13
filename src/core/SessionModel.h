#pragma once

#include "SerialController.h"

#include <QList>
#include <QString>

struct Session {
    QString name;
    SerialConfig config;
};

class SessionModel
{
public:
    void seedDefaults();
    int count() const;
    bool isValid(int row) const;
    int currentRow() const;
    const Session &current() const;
    Session sessionAt(int row) const;
    QList<Session> sessions() const;
    const QList<Session> &sessionList() const;
    QString profileText(const Session &session) const;
    QString currentProfileText() const;

    void replaceAll(const QList<Session> &sessions, int currentRow = 0);
    void setCurrentRow(int row);
    void create(const SerialConfig &config);
    void duplicateCurrent();
    bool renameCurrent(const QString &name);
    bool removeCurrent();
    void updateCurrentConfig(const SerialConfig &config);

private:
    QList<Session> m_sessions;
    int m_currentRow = 0;
};
