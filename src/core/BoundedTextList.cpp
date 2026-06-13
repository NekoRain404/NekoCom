#include "BoundedTextList.h"

namespace BoundedTextList {

QStringList normalize(const QStringList &items, int limit)
{
    QStringList normalized;
    if (limit <= 0) {
        return normalized;
    }
    normalized.reserve(qMin(limit, items.size()));
    for (const QString &item : items) {
        if (!item.trimmed().isEmpty() && !normalized.contains(item)) {
            normalized.append(item);
            if (normalized.size() >= limit) {
                break;
            }
        }
    }
    return normalized;
}

QStringList promote(const QStringList &items, const QString &item, int limit)
{
    if (item.trimmed().isEmpty() || limit <= 0) {
        return normalize(items, limit);
    }
    QStringList promoted;
    promoted.reserve(qMin(limit, items.size() + 1));
    promoted.append(item);
    for (const QString &existing : items) {
        if (existing != item && !existing.trimmed().isEmpty() && promoted.size() < limit) {
            promoted.append(existing);
        }
    }
    return promoted;
}

QStringList removeAt(const QStringList &items, int row)
{
    QStringList result = items;
    if (row >= 0 && row < result.size()) {
        result.removeAt(row);
    }
    return result;
}

}
