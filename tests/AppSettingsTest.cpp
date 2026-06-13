#include "AppSettings.h"

#include <QtTest>

#include <QSettings>
#include <QTemporaryDir>

class AppSettingsTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();
    void loadsDefaultMacrosWhenUnset();
    void savesNormalizedMacroList();
    void skipsWritingUnchangedCommandLists();
    void normalizesLoadedSettingsData();
    void normalizesSetSettingsData();
    void ignoresUnchangedSettingsData();
    void normalizesLoadedSessionProfiles();
    void savesNormalizedSessionProfiles();
    void removesStaleSessionArrayEntries();
    void clampsSavedCurrentSessionRow();
    void clampsLoadedCurrentSessionRow();

private:
    QTemporaryDir m_settingsDir;
};

void AppSettingsTest::initTestCase()
{
    QVERIFY(m_settingsDir.isValid());
    qRegisterMetaType<AppSettingsData>("AppSettingsData");
    QCoreApplication::setOrganizationName(QStringLiteral("NekoComTests"));
    QCoreApplication::setApplicationName(QStringLiteral("AppSettingsTest"));
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_settingsDir.path());
    QSettings().clear();
}

void AppSettingsTest::cleanup()
{
    QSettings().clear();
}

void AppSettingsTest::loadsDefaultMacrosWhenUnset()
{
    AppSettings settings;

    QCOMPARE(settings.loadMacros(), QStringList({QStringLiteral("AT"),
                                                 QStringLiteral("AT+GMR"),
                                                 QStringLiteral("AT+RST"),
                                                 QStringLiteral("AT+IPR?"),
                                                 QStringLiteral("AT+CWMODE=1"),
                                                 QStringLiteral("AT+CWJAP=\"SSID\",\"password\""),
                                                 QStringLiteral("AT+CIFSR"),
                                                 QStringLiteral("AT+CIPSTART=\"TCP\",\"192.168.1.1\",80")}));
}

void AppSettingsTest::savesNormalizedMacroList()
{
    AppSettings settings;

    QStringList input = {QStringLiteral(" AT "), QString(), QStringLiteral("   "), QStringLiteral("AT"), QStringLiteral("AT")};
    for (int i = 0; i < 30; ++i) {
        input.append(QStringLiteral("cmd%1").arg(i));
    }
    settings.saveMacros(input);

    const QStringList macros = settings.loadMacros();
    QCOMPARE(macros.size(), 24);
    QCOMPARE(macros.first(), QStringLiteral(" AT "));
    QCOMPARE(macros.at(1), QStringLiteral("AT"));
    QCOMPARE(macros.at(2), QStringLiteral("cmd0"));
    QVERIFY(!macros.contains(QString()));
    QVERIFY(!macros.contains(QStringLiteral("   ")));
    QCOMPARE(macros.count(QStringLiteral("AT")), 1);
}

void AppSettingsTest::skipsWritingUnchangedCommandLists()
{
    AppSettings settings;
    const QString defaultMacroKey = QStringLiteral("send/macros");
    const QString historyKey = QStringLiteral("send/history");

    settings.saveMacros(settings.loadMacros());
    QVERIFY(!QSettings().contains(defaultMacroKey));

    settings.saveSendHistory({QStringLiteral("AT"), QStringLiteral("AT")});
    QCOMPARE(QSettings().value(historyKey).toStringList(), QStringList({QStringLiteral("AT")}));

    settings.saveSendHistory({QStringLiteral("AT")});
    QCOMPARE(QSettings().value(historyKey).toStringList(), QStringList({QStringLiteral("AT")}));
}

void AppSettingsTest::normalizesLoadedSettingsData()
{
    QSettings settingsStore;
    settingsStore.setValue(QStringLiteral("ui/theme"), QStringLiteral("Broken"));
    settingsStore.setValue(QStringLiteral("ui/scale"), 10);
    settingsStore.setValue(QStringLiteral("terminal/fontFamily"), QString());
    settingsStore.setValue(QStringLiteral("terminal/fontSize"), 99);
    settingsStore.setValue(QStringLiteral("terminal/maxEntries"), 10);
    settingsStore.setValue(QStringLiteral("send/defaultLineEnding"), QStringLiteral("Bad"));
    settingsStore.setValue(QStringLiteral("send/repeatIntervalMs"), 1);
    settingsStore.setValue(QStringLiteral("log/path"), QString());

    AppSettings settings;
    settings.load();
    const AppSettingsData data = settings.data();

    QCOMPARE(data.theme, QStringLiteral("Dark"));
    QCOMPARE(data.uiScale, 80);
    QCOMPARE(data.terminalFontFamily, QStringLiteral("JetBrains Mono"));
    QCOMPARE(data.terminalFontSize, 28);
    QCOMPARE(data.maxTerminalEntries, 200);
    QCOMPARE(data.defaultLineEnding, QStringLiteral("CR & LF (\\r\\n)"));
    QCOMPARE(data.repeatIntervalMs, 50);
    QVERIFY(!data.logPath.trimmed().isEmpty());
}

void AppSettingsTest::normalizesSetSettingsData()
{
    AppSettingsData data;
    data.theme = QStringLiteral("Broken");
    data.uiScale = 1000;
    data.terminalFontFamily.clear();
    data.terminalFontSize = 1;
    data.maxTerminalEntries = 1000000;
    data.defaultLineEnding = QStringLiteral("Bad");
    data.repeatIntervalMs = 1;
    data.logPath.clear();

    AppSettings settings;
    settings.setData(data);

    QCOMPARE(settings.data().theme, QStringLiteral("Dark"));
    QCOMPARE(settings.data().uiScale, 160);
    QCOMPARE(settings.data().terminalFontFamily, QStringLiteral("JetBrains Mono"));
    QCOMPARE(settings.data().terminalFontSize, 10);
    QCOMPARE(settings.data().maxTerminalEntries, 200000);
    QCOMPARE(settings.data().defaultLineEnding, QStringLiteral("CR & LF (\\r\\n)"));
    QCOMPARE(settings.data().repeatIntervalMs, 50);
    QVERIFY(!settings.data().logPath.trimmed().isEmpty());
}

void AppSettingsTest::ignoresUnchangedSettingsData()
{
    AppSettings settings;
    settings.load();

    QVERIFY(!settings.setData(settings.data()));
}

void AppSettingsTest::normalizesLoadedSessionProfiles()
{
    QSettings settingsStore;
    settingsStore.beginWriteArray(QStringLiteral("sessions/items"));
    settingsStore.setArrayIndex(0);
    settingsStore.setValue(QStringLiteral("name"), QStringLiteral("Broken"));
    settingsStore.setValue(QStringLiteral("portName"), QStringLiteral("/dev/test"));
    settingsStore.setValue(QStringLiteral("baudRate"), -9600);
    settingsStore.setValue(QStringLiteral("dataBits"), 12);
    settingsStore.setValue(QStringLiteral("parity"), QStringLiteral("Bad"));
    settingsStore.setValue(QStringLiteral("stopBits"), QStringLiteral("3"));
    settingsStore.setValue(QStringLiteral("flowControl"), QStringLiteral("Magic"));
    settingsStore.endArray();

    AppSettings settings;
    const QList<SavedSession> sessions = settings.loadSessions();
    QCOMPARE(sessions.size(), 1);
    QCOMPARE(sessions.first().config.portName, QStringLiteral("/dev/test"));
    QCOMPARE(sessions.first().config.baudRate, 1);
    QCOMPARE(sessions.first().config.dataBits, 8);
    QCOMPARE(sessions.first().config.parity, QStringLiteral("None"));
    QCOMPARE(sessions.first().config.stopBits, QStringLiteral("1"));
    QCOMPARE(sessions.first().config.flowControl, QStringLiteral("None"));
}

void AppSettingsTest::savesNormalizedSessionProfiles()
{
    SavedSession session;
    session.name = QStringLiteral("Bad profile");
    session.config.portName = QStringLiteral("COM9");
    session.config.baudRate = 8000000;
    session.config.dataBits = 3;
    session.config.parity = QStringLiteral("Bad");
    session.config.stopBits = QStringLiteral("3");
    session.config.flowControl = QStringLiteral("Magic");

    AppSettings settings;
    settings.saveSessions({session}, 0);

    const QList<SavedSession> sessions = settings.loadSessions();
    QCOMPARE(sessions.size(), 1);
    QCOMPARE(sessions.first().config.baudRate, 4000000);
    QCOMPARE(sessions.first().config.dataBits, 5);
    QCOMPARE(sessions.first().config.parity, QStringLiteral("None"));
    QCOMPARE(sessions.first().config.stopBits, QStringLiteral("1"));
    QCOMPARE(sessions.first().config.flowControl, QStringLiteral("None"));
}

void AppSettingsTest::removesStaleSessionArrayEntries()
{
    SavedSession first;
    first.name = QStringLiteral("First");
    first.config.portName = QStringLiteral("COM1");

    SavedSession second;
    second.name = QStringLiteral("Second");
    second.config.portName = QStringLiteral("COM2");

    AppSettings settings;
    settings.saveSessions({first, second}, 1);
    QCOMPARE(settings.loadSessions().size(), 2);

    settings.saveSessions({first}, 0);
    const QList<SavedSession> sessions = settings.loadSessions();
    QCOMPARE(sessions.size(), 1);
    QCOMPARE(sessions.first().name, QStringLiteral("First"));
    QCOMPARE(sessions.first().config.portName, QStringLiteral("COM1"));
}

void AppSettingsTest::clampsSavedCurrentSessionRow()
{
    SavedSession first;
    first.name = QStringLiteral("First");

    SavedSession second;
    second.name = QStringLiteral("Second");

    AppSettings settings;
    settings.saveSessions({first, second}, 99);
    QCOMPARE(settings.savedCurrentSessionRow(), 1);

    settings.saveSessions({}, 99);
    QCOMPARE(settings.savedCurrentSessionRow(), 0);
}

void AppSettingsTest::clampsLoadedCurrentSessionRow()
{
    QSettings settingsStore;
    settingsStore.beginWriteArray(QStringLiteral("sessions/items"));
    settingsStore.setArrayIndex(0);
    settingsStore.setValue(QStringLiteral("name"), QStringLiteral("Only"));
    settingsStore.endArray();
    settingsStore.setValue(QStringLiteral("sessions/currentRow"), -5);

    AppSettings settings;
    QCOMPARE(settings.savedCurrentSessionRow(), 0);
}

QTEST_MAIN(AppSettingsTest)
#include "AppSettingsTest.moc"
