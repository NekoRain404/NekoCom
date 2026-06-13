#pragma once

#include <QStringList>

namespace RecentFileQueue {

struct RemoveResult {
    bool removed = false;
    QStringList files;
    int nextRow = -1;
};

QStringList add(const QStringList &files, const QString &path, int limit);
RemoveResult removeAt(const QStringList &files, int row);

}
