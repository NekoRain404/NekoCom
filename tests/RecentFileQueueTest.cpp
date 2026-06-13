#include "RecentFileQueue.h"

#include <QtTest>

class RecentFileQueueTest : public QObject
{
    Q_OBJECT

private slots:
    void ignoresBlankPathsAndNonPositiveLimits();
    void insertsNewestFirstAndMovesDuplicates();
    void trimsToLimit();
    void removeAtKeepsAdjacentSelection();
    void removeAtRejectsInvalidRows();
};

void RecentFileQueueTest::ignoresBlankPathsAndNonPositiveLimits()
{
    const QStringList existing = {QStringLiteral("/tmp/a.bin"), QStringLiteral("/tmp/b.bin")};

    QCOMPARE(RecentFileQueue::add(existing, QStringLiteral("   "), 24), existing);
    QVERIFY(RecentFileQueue::add(existing, QStringLiteral("/tmp/c.bin"), 0).isEmpty());
}

void RecentFileQueueTest::insertsNewestFirstAndMovesDuplicates()
{
    QStringList files = {QStringLiteral("/tmp/a.bin"), QStringLiteral("/tmp/b.bin"), QStringLiteral("/tmp/c.bin")};

    files = RecentFileQueue::add(files, QStringLiteral("/tmp/b.bin"), 24);

    QCOMPARE(files, QStringList({
        QStringLiteral("/tmp/b.bin"),
        QStringLiteral("/tmp/a.bin"),
        QStringLiteral("/tmp/c.bin"),
    }));
}

void RecentFileQueueTest::trimsToLimit()
{
    QStringList files = {QStringLiteral("/tmp/a.bin"), QStringLiteral("/tmp/b.bin"), QStringLiteral("/tmp/c.bin")};

    files = RecentFileQueue::add(files, QStringLiteral("/tmp/d.bin"), 3);

    QCOMPARE(files, QStringList({
        QStringLiteral("/tmp/d.bin"),
        QStringLiteral("/tmp/a.bin"),
        QStringLiteral("/tmp/b.bin"),
    }));
}

void RecentFileQueueTest::removeAtKeepsAdjacentSelection()
{
    QStringList files = {QStringLiteral("/tmp/a.bin"), QStringLiteral("/tmp/b.bin"), QStringLiteral("/tmp/c.bin")};

    RecentFileQueue::RemoveResult result = RecentFileQueue::removeAt(files, 1);
    QVERIFY(result.removed);
    QCOMPARE(result.files, QStringList({QStringLiteral("/tmp/a.bin"), QStringLiteral("/tmp/c.bin")}));
    QCOMPARE(result.nextRow, 1);

    result = RecentFileQueue::removeAt(result.files, 1);
    QVERIFY(result.removed);
    QCOMPARE(result.files, QStringList({QStringLiteral("/tmp/a.bin")}));
    QCOMPARE(result.nextRow, 0);

    result = RecentFileQueue::removeAt(result.files, 0);
    QVERIFY(result.removed);
    QVERIFY(result.files.isEmpty());
    QCOMPARE(result.nextRow, -1);
}

void RecentFileQueueTest::removeAtRejectsInvalidRows()
{
    const QStringList files = {QStringLiteral("/tmp/a.bin")};

    RecentFileQueue::RemoveResult result = RecentFileQueue::removeAt(files, -1);
    QVERIFY(!result.removed);
    QCOMPARE(result.files, files);
    QCOMPARE(result.nextRow, -1);

    result = RecentFileQueue::removeAt(files, 1);
    QVERIFY(!result.removed);
    QCOMPARE(result.files, files);
}

QTEST_MAIN(RecentFileQueueTest)
#include "RecentFileQueueTest.moc"
