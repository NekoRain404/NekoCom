#include "LogPanel.h"

#include <QtTest>

#include <QCheckBox>
#include <QLabel>

class LogPanelTest : public QObject
{
    Q_OBJECT

private slots:
    void appliesStateWithoutCallbacks();
    void emitsEnabledCallback();
    void displaysFileNameWithPathTooltip();
};

namespace {
struct Probe {
    int enabledChanges = 0;
    bool lastEnabled = false;
};

void captureEnabled(void *context, bool enabled)
{
    auto *probe = static_cast<Probe *>(context);
    ++probe->enabledChanges;
    probe->lastEnabled = enabled;
}

QCheckBox *saveCheckFor(LogPanel &panel)
{
    const auto checks = panel.findChildren<QCheckBox *>();
    for (QCheckBox *check : checks) {
        if (check->text() == QStringLiteral("Save log to file")) {
            return check;
        }
    }
    return nullptr;
}

QLabel *pathLabelFor(LogPanel &panel)
{
    const auto labels = panel.findChildren<QLabel *>();
    for (QLabel *label : labels) {
        if (label->property("t").isValid()) {
            return label;
        }
    }
    return nullptr;
}
}

void LogPanelTest::appliesStateWithoutCallbacks()
{
    LogPanel panel;
    Probe probe;
    panel.setEnabledChangedCallback(&probe, captureEnabled);

    panel.setLoggingEnabled(true);
    QCOMPARE(probe.enabledChanges, 0);
    QVERIFY(panel.loggingEnabled());
}

void LogPanelTest::emitsEnabledCallback()
{
    LogPanel panel;
    Probe probe;
    panel.setEnabledChangedCallback(&probe, captureEnabled);
    auto *check = saveCheckFor(panel);
    QVERIFY(check);

    check->setChecked(true);
    QCOMPARE(probe.enabledChanges, 1);
    QVERIFY(probe.lastEnabled);
}

void LogPanelTest::displaysFileNameWithPathTooltip()
{
    LogPanel panel;
    const QString path = QStringLiteral("/tmp/nekocom/session.log");
    panel.setPath(path);

    auto *label = pathLabelFor(panel);
    QVERIFY(label);
    QCOMPARE(label->text(), QStringLiteral("session.log"));
    QCOMPARE(label->toolTip(), path);
    QCOMPARE(panel.path(), path);
}

QTEST_MAIN(LogPanelTest)
#include "LogPanelTest.moc"
