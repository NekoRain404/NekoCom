#include "RecentFileQueue.h"

namespace RecentFileQueue {

QStringList add(const QStringList &files, const QString &path, int limit)
{
    QStringList result;
    const QString trimmed = path.trimmed();
    if (trimmed.isEmpty() || limit <= 0) {
        return files.mid(0, qMax(0, limit));
    }

    result.reserve(qMin(limit, files.size() + 1));
    result.append(path);
    for (const QString &file : files) {
        if (file != path && result.size() < limit) {
            result.append(file);
        }
    }
    return result;
}

RemoveResult removeAt(const QStringList &files, int row)
{
    RemoveResult result;
    result.files = files;
    if (row < 0 || row >= result.files.size()) {
        return result;
    }
    result.files.removeAt(row);
    result.removed = true;
    if (!result.files.isEmpty()) {
        result.nextRow = row < result.files.size() ? row : result.files.size() - 1;
    }
    return result;
}

}
