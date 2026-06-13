#include "BoundedTextList.h"

#include <QtTest>

class BoundedTextListTest : public QObject
{
    Q_OBJECT

private slots:
    void normalizesByDroppingBlankDuplicateAndOverflowItems();
    void promoteAddsNewestAndMovesDuplicates();
    void promoteIgnoresBlankItems();
    void removeAtHandlesValidAndInvalidRows();
};

void BoundedTextListTest::normalizesByDroppingBlankDuplicateAndOverflowItems()
{
    const QStringList items = {
        QStringLiteral(" AT "),
        QString(),
        QStringLiteral("   "),
        QStringLiteral("AT"),
        QStringLiteral("AT"),
        QStringLiteral("RST"),
    };

    QCOMPARE(BoundedTextList::normalize(items, 3), QStringList({
        QStringLiteral(" AT "),
        QStringLiteral("AT"),
        QStringLiteral("RST"),
    }));
    QVERIFY(BoundedTextList::normalize(items, 0).isEmpty());
}

void BoundedTextListTest::promoteAddsNewestAndMovesDuplicates()
{
    QStringList items = {QStringLiteral("AT"), QStringLiteral("RST"), QStringLiteral("status?")};

    QCOMPARE(BoundedTextList::promote(items, QStringLiteral("RST"), 3), QStringList({
        QStringLiteral("RST"),
        QStringLiteral("AT"),
        QStringLiteral("status?"),
    }));

    QCOMPARE(BoundedTextList::promote(items, QStringLiteral("TEMP?"), 3), QStringList({
        QStringLiteral("TEMP?"),
        QStringLiteral("AT"),
        QStringLiteral("RST"),
    }));
}

void BoundedTextListTest::promoteIgnoresBlankItems()
{
    const QStringList items = {QStringLiteral("AT"), QStringLiteral("AT"), QStringLiteral("RST")};

    QCOMPARE(BoundedTextList::promote(items, QStringLiteral("  "), 24), QStringList({
        QStringLiteral("AT"),
        QStringLiteral("RST"),
    }));
}

void BoundedTextListTest::removeAtHandlesValidAndInvalidRows()
{
    const QStringList items = {QStringLiteral("AT"), QStringLiteral("RST")};

    QCOMPARE(BoundedTextList::removeAt(items, 1), QStringList({QStringLiteral("AT")}));
    QCOMPARE(BoundedTextList::removeAt(items, -1), items);
    QCOMPARE(BoundedTextList::removeAt(items, 2), items);
}

QTEST_MAIN(BoundedTextListTest)
#include "BoundedTextListTest.moc"
