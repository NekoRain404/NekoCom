#include "SessionModel.h"

#include <QtTest>

class SessionModelTest : public QObject
{
    Q_OBJECT

private slots:
    void seedsDefaultProfile();
    void replacesProfilesAndClampsCurrentRow();
    void switchesCurrentRowWithoutChangingProfiles();
    void createsDuplicatesRenamesAndRemovesProfiles();
};

void SessionModelTest::seedsDefaultProfile()
{
    SessionModel model;
    model.seedDefaults();

    QCOMPARE(model.count(), 1);
    QCOMPARE(model.currentRow(), 0);
    QCOMPARE(model.current().name, QStringLiteral("Session 1"));
    QCOMPARE(model.current().config.baudRate, 115200);
    QCOMPARE(model.currentProfileText(), QStringLiteral("115200  8-N-1"));
}

void SessionModelTest::replacesProfilesAndClampsCurrentRow()
{
    SessionModel model;
    model.replaceAll({}, 5);

    QCOMPARE(model.count(), 1);
    QCOMPARE(model.current().name, QStringLiteral("Session 1"));

    Session first;
    first.name = QStringLiteral("   ");
    first.config.baudRate = 9600;
    Session second;
    second.name = QStringLiteral("Second");
    second.config.baudRate = 230400;

    model.replaceAll({first, second}, 99);

    QCOMPARE(model.count(), 2);
    QCOMPARE(model.currentRow(), 1);
    QCOMPARE(model.sessionAt(0).name, QStringLiteral("Session"));
    QCOMPARE(model.current().name, QStringLiteral("Second"));
}

void SessionModelTest::switchesCurrentRowWithoutChangingProfiles()
{
    Session first;
    first.name = QStringLiteral("First");
    first.config.baudRate = 9600;
    Session second;
    second.name = QStringLiteral("Second");
    second.config.baudRate = 230400;

    SessionModel model;
    model.replaceAll({first, second}, 0);

    model.setCurrentRow(1);
    QCOMPARE(model.currentRow(), 1);
    QCOMPARE(model.current().name, QStringLiteral("Second"));
    QCOMPARE(model.sessionAt(0).config.baudRate, 9600);
    QCOMPARE(model.sessionAt(1).config.baudRate, 230400);
}

void SessionModelTest::createsDuplicatesRenamesAndRemovesProfiles()
{
    SessionModel model;
    model.seedDefaults();

    SerialConfig config;
    config.portName = QStringLiteral("COM9");
    config.baudRate = 57600;
    model.create(config);

    QCOMPARE(model.count(), 2);
    QCOMPARE(model.currentRow(), 1);
    QCOMPARE(model.current().name, QStringLiteral("Session 2"));
    QCOMPARE(model.current().config.portName, QStringLiteral("COM9"));

    model.duplicateCurrent();
    QCOMPARE(model.count(), 3);
    QCOMPARE(model.currentRow(), 2);
    QCOMPARE(model.current().name, QStringLiteral("Session 2 Copy"));
    QCOMPARE(model.current().config.baudRate, 57600);

    QVERIFY(!model.renameCurrent(QStringLiteral("   ")));
    QVERIFY(model.renameCurrent(QStringLiteral("  Device A  ")));
    QCOMPARE(model.current().name, QStringLiteral("Device A"));

    QVERIFY(model.removeCurrent());
    QCOMPARE(model.count(), 2);
    QCOMPARE(model.currentRow(), 1);
    QCOMPARE(model.current().name, QStringLiteral("Session 2"));

    QVERIFY(model.removeCurrent());
    QCOMPARE(model.count(), 1);
    QVERIFY(!model.removeCurrent());
    QCOMPARE(model.current().name, QStringLiteral("Session 1"));
}

QTEST_MAIN(SessionModelTest)
#include "SessionModelTest.moc"
