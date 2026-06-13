#include "ConnectionUiState.h"

#include "ByteFormat.h"
#include "StringUtils.h"


QList<ConnectionSessionRow> ConnectionUiState::sessionRows(const SessionModel &sessions, bool connected)
{
    QList<ConnectionSessionRow> rows;
    const QList<Session> &sessionList = sessions.sessionList();
    rows.reserve(sessionList.size());
    for (int i = 0; i < sessionList.size(); ++i) {
        const Session &session = sessionList[i];
        const bool current = i == sessions.currentRow();
        rows.append({
            session.name,
            session.config.portName.isEmpty() ? latin1("No port selected") : session.config.portName,
            sessions.profileText(session),
            current,
            !connected || current,
        });
    }
    return rows;
}

bool ConnectionUiState::controlsEditable(bool connected)
{
    return !connected;
}

QString ConnectionUiState::connectionLogMessage(bool connected, const QString &portName)
{
    return connected ? joinLatin1("Port opened: ", portName)
                     : joinLatin1("Port closed: ", portName);
}

ConnectionStatusText ConnectionUiState::statusText(const SessionModel &sessions,
                                                   bool connected,
                                                   bool displayPaused,
                                                   const QString &portName,
                                                   qint64 rxBytes,
                                                   qint64 txBytes,
                                                   qint64 pendingTxBytes,
                                                   int runtimeSeconds)
{
    const Session &session = sessions.current();
    QString left = connected ? latin1("Connected") : latin1("Disconnected");
    if (displayPaused) {
        left += QLatin1String(" / Paused");
    }
    left += QLatin1Char(' ');
    left += portName;
    left += QLatin1String("  ");
    left += sessions.profileText(session);

    QString right = QLatin1String("RX: ");
    right += ByteFormat::byteCount(rxBytes);
    right += QLatin1String("    TX: ");
    right += ByteFormat::byteCount(txBytes);
    if (pendingTxBytes > 0) {
        right += QLatin1String(" + ");
        right += ByteFormat::byteCount(pendingTxBytes);
        right += QLatin1String(" queued");
    }
    right += QLatin1String("    00:");
    ByteFormat::appendDecimal(right, runtimeSeconds / 60, 2);
    right += QLatin1Char(':');
    ByteFormat::appendDecimal(right, runtimeSeconds % 60, 2);

    return {left, right};
}
