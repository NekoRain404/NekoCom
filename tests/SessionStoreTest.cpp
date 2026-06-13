#include "SessionStore.h"

#include "AppSettings.h"
#include "SessionModel.h"

#include <QtTest>

#include <QSettings>
#include <QTemporaryDir>

class SessionStoreTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();
    void loadsSavedSessionsIntoModel();
    void savesModelImmediately();
    void flushesScheduledSave();

private:
    QTemporaryDir m_settingsDir;
};

void SessionStoreTest::initTestCase()
{
    QVERIFY(m_settingsDir.isValid());
    QCoreApplication::setOrganizationName(QStringLiteral("NekoComTests"));
    QCoreApplication::setApplicationName(QStringLiteral("SessionStoreTest"));
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_settingsDir.path());
    QSettings().clear();
}

void SessionStoreTest::cleanup()
{
    QSettings().clear();
}

void SessionStoreTest::loadsSavedSessionsIntoModel()
{
    SavedSession first;
    first.name = QStringLiteral("First");
    first.config.portName = QStringLiteral("COM1");
    first.config.baudRate = 9600;

    SavedSession second;
    second.name = QStringLiteral("Second");
    second.config.portName = QStringLiteral("COM2");
    second.config.baudRate = 230400;

    AppSettings settings;
    settings.saveSessions({first, second}, 1);

    SessionModel model;
    SessionStore store(&settings, &model);
    store.load();

    QCOMPARE(model.count(), 2);
    QCOMPARE(model.currentRow(), 1);
    QCOMPARE(model.current().name, QStringLiteral("Second"));
    QCOMPARE(model.current().config.portName, QStringLiteral("COM2"));
    QCOMPARE(model.sessionAt(0).config.baudRate, 9600);
}

void SessionStoreTest::savesModelImmediately()
{
    AppSettings settings;
    SessionModel model;
    model.seedDefaults();
    SerialConfig config;
    config.portName = QStringLiteral("COM9");
    config.baudRate = 57600;
    model.create(config);

    SessionStore store(&settings, &model);
    store.saveNow();

    const QList<SavedSession> saved = settings.loadSessions();
    QCOMPARE(saved.size(), 2);
    QCOMPARE(settings.savedCurrentSessionRow(), 1);
    QCOMPARE(saved.at(1).config.portName, QStringLiteral("COM9"));
}

void SessionStoreTest::flushesScheduledSave()
{
    AppSettings settings;
    SessionModel model;
    model.seedDefaults();

    SessionStore store(&settings, &model);
    store.scheduleSave();
    QVERIFY(store.savePending());
    store.flush();

    QVERIFY(!store.savePending());
    const QList<SavedSession> saved = settings.loadSessions();
    QCOMPARE(saved.size(), 1);
    QCOMPARE(saved.first().name, QStringLiteral("Session 1"));
}

QTEST_MAIN(SessionStoreTest)
#include "SessionStoreTest.moc"
