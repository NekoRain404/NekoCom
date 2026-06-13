#pragma once

#include <QByteArray>
#include <QtGlobal>
#include <QString>

namespace ByteFormat {
QString byteCount(qint64 bytes);
QString hexText(const QByteArray &bytes);
void appendHexText(QString &text, const QByteArray &bytes);
QByteArray parseHexText(const QString &value, bool *ok, QString *error = nullptr);
QString visibleString(const QString &value);
QString visibleText(const QByteArray &bytes);
void appendUnsignedNumber(QString &text, quint64 value, int minimumWidth = 0, int base = 10);
void appendDecimal(QString &text, qint64 value, int minimumWidth = 0);
}
