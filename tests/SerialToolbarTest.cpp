#include "SerialToolbar.h"

#include <QtTest>

#include <QAction>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QToolButton>

class SerialToolbarTest : public QObject
{
    Q_OBJECT

private slots:
    void appliesConfigWithoutCallbacks();
    void selectsPortDataOverDisplayText();
    void connectButtonShowsNextAction();
    void emitsCommandCallbacks();
    void emitsConfigAndLineCallbacks();
};

namespace {
struct Probe {
    int connects = 0;
    int refreshes = 0;
    int settings = 0;
    int configChanges = 0;
    int dtrChanges = 0;
    int rtsChanges = 0;
    bool lastDtr = false;
    bool lastRts = false;
};

void countConnect(void *context)
{
    ++static_cast<Probe *>(context)->connects;
}

void countRefresh(void *context)
{
    ++static_cast<Probe *>(context)->refreshes;
}

void countSettings(void *context)
{
    ++static_cast<Probe *>(context)->settings;
}

void countConfig(void *context)
{
    ++static_cast<Probe *>(context)->configChanges;
}

void captureDtr(void *context, bool enabled)
{
    auto *probe = static_cast<Probe *>(context);
    ++probe->dtrChanges;
    probe->lastDtr = enabled;
}

void captureRts(void *context, bool enabled)
{
    auto *probe = static_cast<Probe *>(context);
    ++probe->rtsChanges;
    probe->lastRts = enabled;
}

QComboBox *portComboFor(SerialToolbar &toolbar)
{
    const auto combos = toolbar.findChildren<QComboBox *>();
    for (QComboBox *combo : combos) {
        if (combo->lineEdit() && combo->lineEdit()->placeholderText().contains(QStringLiteral("tty"))) {
            return combo;
        }
    }
    return nullptr;
}

QComboBox *baudComboFor(SerialToolbar &toolbar)
{
    const auto combos = toolbar.findChildren<QComboBox *>();
    for (QComboBox *combo : combos) {
        if (combo->lineEdit() && combo->lineEdit()->placeholderText().contains(QStringLiteral("baud"))) {
            return combo;
        }
    }
    return nullptr;
}

QToolButton *toolButtonFor(SerialToolbar &toolbar, const QString &text)
{
    const auto buttons = toolbar.findChildren<QToolButton *>();
    for (QToolButton *button : buttons) {
        if (button->text() == text) {
            return button;
        }
    }
    return nullptr;
}

QPushButton *connectButtonFor(SerialToolbar &toolbar)
{
    const auto buttons = toolbar.findChildren<QPushButton *>();
    for (QPushButton *button : buttons) {
        if (button->objectName() == QStringLiteral("con")) {
            return button;
        }
    }
    return nullptr;
}

QAction *lineActionFor(SerialToolbar &toolbar, const QString &text)
{
    const auto actions = toolbar.findChildren<QAction *>();
    for (QAction *action : actions) {
        if (action->text() == text) {
            return action;
        }
    }
    return nullptr;
}
}

void SerialToolbarTest::appliesConfigWithoutCallbacks()
{
    SerialToolbar toolbar;
    Probe probe;
    toolbar.setConfigChangedCallback(&probe, countConfig);
    toolbar.setDtrChangedCallback(&probe, captureDtr);
    toolbar.setRtsChangedCallback(&probe, captureRts);
    toolbar.setPorts({{QStringLiteral("USB Serial  ttyUSB0"), QStringLiteral("/dev/ttyUSB0")}},
                     QStringLiteral("/dev/ttyUSB0"));

    SerialConfig config;
    config.portName = QStringLiteral("/dev/ttyUSB0");
    config.baudRate = 921600;
    config.dataBits = 7;
    config.parity = QStringLiteral("Even");
    config.stopBits = QStringLiteral("2");
    config.flowControl = QStringLiteral("RTS/CTS");
    config.dtr = true;
    config.rts = true;
    toolbar.setConfig(config);

    const SerialConfig actual = toolbar.currentConfig();
    QCOMPARE(actual.portName, config.portName);
    QCOMPARE(actual.baudRate, config.baudRate);
    QCOMPARE(actual.dataBits, config.dataBits);
    QCOMPARE(actual.parity, config.parity);
    QCOMPARE(actual.stopBits, config.stopBits);
    QCOMPARE(actual.flowControl, config.flowControl);
    QVERIFY(actual.dtr);
    QVERIFY(actual.rts);
    QCOMPARE(probe.configChanges, 0);
    QCOMPARE(probe.dtrChanges, 0);
    QCOMPARE(probe.rtsChanges, 0);
}

void SerialToolbarTest::selectsPortDataOverDisplayText()
{
    SerialToolbar toolbar;
    toolbar.setPorts({{QStringLiteral("USB Serial  ttyUSB0"), QStringLiteral("/dev/ttyUSB0")}},
                     QStringLiteral("/dev/ttyUSB0"));

    QCOMPARE(toolbar.selectedPortName(), QStringLiteral("/dev/ttyUSB0"));
    auto *portCombo = portComboFor(toolbar);
    QVERIFY(portCombo);
    portCombo->setEditText(QStringLiteral("/dev/custom0"));
    QCOMPARE(toolbar.selectedPortName(), QStringLiteral("/dev/custom0"));
}

void SerialToolbarTest::connectButtonShowsNextAction()
{
    SerialToolbar toolbar;
    auto *connectButton = connectButtonFor(toolbar);
    QVERIFY(connectButton);

    QCOMPARE(connectButton->text(), QStringLiteral("Connect"));
    toolbar.setConnected(true);
    QCOMPARE(connectButton->text(), QStringLiteral("Disconnect"));
    toolbar.setConnected(false);
    QCOMPARE(connectButton->text(), QStringLiteral("Connect"));
}

void SerialToolbarTest::emitsCommandCallbacks()
{
    SerialToolbar toolbar;
    Probe probe;
    toolbar.setConnectRequestedCallback(&probe, countConnect);
    toolbar.setRefreshRequestedCallback(&probe, countRefresh);
    toolbar.setSettingsRequestedCallback(&probe, countSettings);

    auto *connectButton = connectButtonFor(toolbar);
    auto *scanButton = toolButtonFor(toolbar, QStringLiteral("Scan"));
    auto *prefsButton = toolButtonFor(toolbar, QStringLiteral("Prefs"));
    QVERIFY(connectButton);
    QVERIFY(scanButton);
    QVERIFY(prefsButton);

    QTest::mouseClick(connectButton, Qt::LeftButton);
    QTest::mouseClick(scanButton, Qt::LeftButton);
    QTest::mouseClick(prefsButton, Qt::LeftButton);

    QCOMPARE(probe.connects, 1);
    QCOMPARE(probe.refreshes, 1);
    QCOMPARE(probe.settings, 1);
}

void SerialToolbarTest::emitsConfigAndLineCallbacks()
{
    SerialToolbar toolbar;
    Probe probe;
    toolbar.setConfigChangedCallback(&probe, countConfig);
    toolbar.setDtrChangedCallback(&probe, captureDtr);
    toolbar.setRtsChangedCallback(&probe, captureRts);
    toolbar.setPorts({{QStringLiteral("USB Serial  ttyUSB0"), QStringLiteral("/dev/ttyUSB0")},
                      {QStringLiteral("USB Serial  ttyUSB1"), QStringLiteral("/dev/ttyUSB1")}},
                     QStringLiteral("/dev/ttyUSB0"));

    auto *portCombo = portComboFor(toolbar);
    QVERIFY(portCombo);
    portCombo->setCurrentIndex(1);

    QAction *sevenBits = lineActionFor(toolbar, QStringLiteral("7"));
    QAction *dtr = lineActionFor(toolbar, QStringLiteral("DTR"));
    QAction *rts = lineActionFor(toolbar, QStringLiteral("RTS"));
    QVERIFY(sevenBits);
    QVERIFY(dtr);
    QVERIFY(rts);

    sevenBits->trigger();
    dtr->trigger();
    rts->trigger();

    QVERIFY(probe.configChanges >= 2);
    QCOMPARE(probe.dtrChanges, 1);
    QCOMPARE(probe.rtsChanges, 1);
    QVERIFY(probe.lastDtr);
    QVERIFY(probe.lastRts);
    QCOMPARE(toolbar.currentConfig().dataBits, 7);
}

QTEST_MAIN(SerialToolbarTest)
#include "SerialToolbarTest.moc"
