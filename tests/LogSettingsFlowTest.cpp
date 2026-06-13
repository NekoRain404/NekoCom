#include "LogSettingsFlow.h"

#include <QtTest>

class LogSettingsFlowTest : public QObject
{
    Q_OBJECT

private slots:
    void ignoresUnchangedPath();
    void reportsChangedPath();
    void reportsEnabledState();
};

void LogSettingsFlowTest::ignoresUnchangedPath()
{
    const LogPathFeedback feedback = LogSettingsFlow::pathChanged(QStringLiteral("/tmp/a.log"),
                                                                  QStringLiteral("/tmp/a.log"));

    QVERIFY(!feedback.changed);
    QVERIFY(feedback.statusMessage.isEmpty());
}

void LogSettingsFlowTest::reportsChangedPath()
{
    const LogPathFeedback feedback = LogSettingsFlow::pathChanged(QStringLiteral("/tmp/a.log"),
                                                                  QStringLiteral("/tmp/b.log"));

    QVERIFY(feedback.changed);
    QCOMPARE(feedback.statusMessage, QStringLiteral("Log path updated"));
}

void LogSettingsFlowTest::reportsEnabledState()
{
    LogEnabledFeedback feedback = LogSettingsFlow::enabledChanged(true);
    QVERIFY(feedback.clearFailure);
    QCOMPARE(feedback.statusMessage, QStringLiteral("Logging enabled"));

    feedback = LogSettingsFlow::enabledChanged(false);
    QVERIFY(!feedback.clearFailure);
    QCOMPARE(feedback.statusMessage, QStringLiteral("Logging disabled"));
}

QTEST_MAIN(LogSettingsFlowTest)
#include "LogSettingsFlowTest.moc"
