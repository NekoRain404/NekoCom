#pragma once

#include <QString>

inline QString latin1(const char *text)
{
    return QString::fromLatin1(text);
}

inline QString joinLatin1(const char *prefix, const QString &value)
{
    return latin1(prefix) + value;
}
