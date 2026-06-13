#pragma once

#include <QStringList>

namespace BoundedTextList {

QStringList normalize(const QStringList &items, int limit);
QStringList promote(const QStringList &items, const QString &item, int limit);
QStringList removeAt(const QStringList &items, int row);

}
