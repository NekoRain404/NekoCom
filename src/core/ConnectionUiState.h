#pragma once

#include "SessionModel.h"

#include <QList>
#include <QString>

struct ConnectionSessionRow {
    QString name;
    QString port;
    QString profile;
    bool current = false;
    bool enabled = true;
};

struct ConnectionStatusText {
    QString left;
    QString right;
};

class ConnectionUiState
{
public:
    static QList<ConnectionSessionRow> sessionRows(const SessionModel &sessions, bool connected);
    static bool controlsEditable(bool connected);
    static QString connectionLogMessage(bool connected, const QString &portName);
    static ConnectionStatusText statusText(const SessionModel &sessions,
                                           bool connected,
                                           bool displayPaused,
                                           const QString &portName,
                                           qint64 rxBytes,
                                           qint64 txBytes,
                                           qint64 pendingTxBytes,
                                           int runtimeSeconds);
};
