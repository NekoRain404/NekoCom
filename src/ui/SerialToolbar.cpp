#include "SerialToolbar.h"

#include <QAction>
#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIntValidator>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStyle>
#include <QToolButton>
#include "StringUtils.h"

namespace {

QLabel *smallLabel(const QString &text)
{
    auto *label = new QLabel(text);
    label->setProperty("t", "m");
    return label;
}

const char *const *lineChoices(int group)
{
    static const char *const values[][5] = {
        {"5", "6", "7", "8", nullptr},
        {"None", "Even", "Odd", "Mark", "Space"},
        {"1", "1.5", "2", nullptr, nullptr},
        {"None", "RTS/CTS", "XON/XOFF", nullptr, nullptr},
    };
    return values[group];
}

int lineChoiceCount(int group)
{
    const char *const *values = lineChoices(group);
    int count = 0;
    while (values[count]) {
        ++count;
    }
    return count;
}
}

SerialToolbar::SerialToolbar(QWidget *parent)
    : QFrame(parent)
{
    buildUi();
}

void SerialToolbar::setConnectRequestedCallback(void *context, VoidCallback callback)
{
    m_connectContext = context;
    m_connectCallback = callback;
}

void SerialToolbar::setRefreshRequestedCallback(void *context, VoidCallback callback)
{
    m_refreshContext = context;
    m_refreshCallback = callback;
}

void SerialToolbar::setSettingsRequestedCallback(void *context, VoidCallback callback)
{
    m_settingsContext = context;
    m_settingsCallback = callback;
}

void SerialToolbar::setConfigChangedCallback(void *context, VoidCallback callback)
{
    m_configChangedContext = context;
    m_configChangedCallback = callback;
}

void SerialToolbar::setDtrChangedCallback(void *context, BoolCallback callback)
{
    m_dtrContext = context;
    m_dtrCallback = callback;
}

void SerialToolbar::setRtsChangedCallback(void *context, BoolCallback callback)
{
    m_rtsContext = context;
    m_rtsCallback = callback;
}

void SerialToolbar::setPorts(const QList<SerialPortItem> &ports, const QString &fallbackPort)
{
    if (!m_portCombo) {
        return;
    }
    const QSignalBlocker blocker(m_portCombo);
    m_portCombo->clear();
    for (const SerialPortItem &port : ports) {
        m_portCombo->addItem(port.displayName, port.portName);
    }
    if (ports.isEmpty()) {
        m_portCombo->setEditText(fallbackPort);
        return;
    }

    const int index = m_portCombo->findData(fallbackPort);
    if (index >= 0) {
        m_portCombo->setCurrentIndex(index);
    } else if (!fallbackPort.isEmpty()) {
        m_portCombo->setEditText(fallbackPort);
    }
}

QString SerialToolbar::selectedPortName() const
{
    if (!m_portCombo) {
        return {};
    }
    const int index = m_portCombo->currentIndex();
    if (index >= 0 && m_portCombo->currentText() == m_portCombo->itemText(index)) {
        const QString port = m_portCombo->itemData(index).toString();
        if (!port.isEmpty()) {
            return port;
        }
    }
    const QString text = m_portCombo->currentText().trimmed();
    const int separator = text.indexOf(QLatin1String("  "));
    return separator >= 0 ? text.left(separator) : text;
}

SerialConfig SerialToolbar::currentConfig() const
{
    SerialConfig config;
    config.portName = selectedPortName();
    config.baudRate = m_baudCombo ? m_baudCombo->currentText().trimmed().toInt() : 0;
    config.dataBits = lineValue(0).toInt();
    config.parity = lineValue(1);
    config.stopBits = lineValue(2);
    config.flowControl = lineValue(3);
    config.dtr = dtrChecked();
    config.rts = rtsChecked();
    return config;
}

void SerialToolbar::setConfig(const SerialConfig &config)
{
    if (!m_portCombo || !m_baudCombo || !m_dtrCheck || !m_rtsCheck) {
        return;
    }
    m_updating = true;
    const QSignalBlocker portBlocker(m_portCombo);
    const QSignalBlocker baudBlocker(m_baudCombo);
    const QSignalBlocker dtrBlocker(m_dtrCheck);
    const QSignalBlocker rtsBlocker(m_rtsCheck);

    const int portIndex = m_portCombo->findData(config.portName);
    if (portIndex >= 0) {
        m_portCombo->setCurrentIndex(portIndex);
    } else {
        m_portCombo->setEditText(config.portName);
    }
    m_baudCombo->setCurrentText(QString::number(config.baudRate));
    setLineValue(0, QString::number(config.dataBits));
    setLineValue(1, config.parity);
    setLineValue(2, config.stopBits);
    setLineValue(3, config.flowControl);
    m_dtrCheck->setChecked(config.dtr);
    m_rtsCheck->setChecked(config.rts);
    m_updating = false;
}

void SerialToolbar::setConnected(bool connected)
{
    if (!m_connectButton) {
        return;
    }
    m_connectButton->setText(connected ? latin1("Disconnect") : latin1("Connect"));
    m_connectButton->setProperty("on", connected);
    m_connectButton->style()->unpolish(m_connectButton);
    m_connectButton->style()->polish(m_connectButton);
}

void SerialToolbar::setControlsEditable(bool editable)
{
    if (m_portCombo) m_portCombo->setEnabled(editable);
    if (m_baudCombo) m_baudCombo->setEnabled(editable);
    if (m_refreshPortsButton) m_refreshPortsButton->setEnabled(editable);

    QAction **groups[] = {m_dataBitsActions, m_parityActions, m_stopBitsActions, m_flowActions};
    for (int group = 0; group < 4; ++group) {
        for (int i = 0; i < lineChoiceCount(group); ++i) {
            if (groups[group][i]) {
                groups[group][i]->setEnabled(editable);
            }
        }
    }
}

void SerialToolbar::setDtrChecked(bool enabled)
{
    if (!m_dtrCheck) {
        return;
    }
    const QSignalBlocker blocker(m_dtrCheck);
    m_dtrCheck->setChecked(enabled);
}

void SerialToolbar::setRtsChecked(bool enabled)
{
    if (!m_rtsCheck) {
        return;
    }
    const QSignalBlocker blocker(m_rtsCheck);
    m_rtsCheck->setChecked(enabled);
}

bool SerialToolbar::dtrChecked() const
{
    return m_dtrCheck && m_dtrCheck->isChecked();
}

bool SerialToolbar::rtsChecked() const
{
    return m_rtsCheck && m_rtsCheck->isChecked();
}

void SerialToolbar::buildUi()
{
    setObjectName(latin1("top"));
    auto *layout = new QGridLayout(this);
    layout->setContentsMargins(12, 6, 12, 6);
    layout->setHorizontalSpacing(8);
    layout->setVerticalSpacing(2);

    m_portCombo = new QComboBox;
    m_portCombo->setObjectName(latin1("tc"));
    m_portCombo->setEditable(true);
    m_portCombo->setInsertPolicy(QComboBox::NoInsert);
    m_portCombo->lineEdit()->setPlaceholderText(latin1("/dev/ttyUSB0 or COM1"));
    m_portCombo->setMinimumWidth(180);

    m_refreshPortsButton = new QToolButton;
    m_refreshPortsButton->setObjectName(latin1("tb"));
    m_refreshPortsButton->setText(latin1("Scan"));

    m_settingsButton = new QToolButton;
    m_settingsButton->setObjectName(latin1("set"));
    m_settingsButton->setText(latin1("Prefs"));

    m_baudCombo = new QComboBox;
    m_baudCombo->setObjectName(latin1("tc"));
    m_baudCombo->setMaximumWidth(108);
    m_baudCombo->addItems({latin1("9600"), latin1("19200"), latin1("38400"), latin1("57600"), latin1("115200"), latin1("230400"), latin1("460800"), latin1("921600")});
    m_baudCombo->setEditable(true);
    m_baudCombo->setInsertPolicy(QComboBox::NoInsert);
    m_baudCombo->setValidator(new QIntValidator(1, 4000000, m_baudCombo));
    m_baudCombo->lineEdit()->setPlaceholderText(latin1("Custom baud"));
    m_baudCombo->setCurrentText(latin1("115200"));

    m_connectButton = new QPushButton;
    m_connectButton->setObjectName(latin1("con"));

    m_lineSettingsButton = new QToolButton;
    m_lineSettingsButton->setPopupMode(QToolButton::InstantPopup);
    m_lineSettingsButton->setMinimumWidth(150);
    auto *lineMenu = new QMenu(m_lineSettingsButton);
    const auto addLineGroup = [&](const char *title, QAction **actions, int group) {
        QMenu *subMenu = lineMenu->addMenu(latin1(title));
        const char *const *values = lineChoices(group);
        for (int i = 0; values[i]; ++i) {
            actions[i] = subMenu->addAction(latin1(values[i]));
            actions[i]->setCheckable(true);
            connect(actions[i], &QAction::triggered, this, [this, group, i]() {
                setLineIndex(group, i, true);
            });
        }
    };
    addLineGroup("Data bits", m_dataBitsActions, 0);
    addLineGroup("Parity", m_parityActions, 1);
    addLineGroup("Stop bits", m_stopBitsActions, 2);
    addLineGroup("Flow control", m_flowActions, 3);
    lineMenu->addSeparator();
    m_dtrCheck = lineMenu->addAction(latin1("DTR"));
    m_rtsCheck = lineMenu->addAction(latin1("RTS"));
    m_dtrCheck->setCheckable(true);
    m_rtsCheck->setCheckable(true);
    for (int group = 0; group < 4; ++group) {
        updateLineActions(group);
    }
    updateLineButtonText();
    m_lineSettingsButton->setMenu(lineMenu);

    auto *portContainer = new QWidget;
    auto *portLayout = new QHBoxLayout(portContainer);
    portLayout->setContentsMargins(0, 0, 0, 0);
    portLayout->setSpacing(6);
    portLayout->addWidget(m_portCombo, 1);
    portLayout->addWidget(m_refreshPortsButton);

    int column = 0;
    const auto addField = [&](const QString &label, QWidget *field) {
        layout->addWidget(smallLabel(label), 0, column);
        layout->addWidget(field, 1, column++);
    };
    addField(latin1("Port"), portContainer);
    addField(latin1("Baud"), m_baudCombo);
    layout->addWidget(m_lineSettingsButton, 1, column);
    layout->addWidget(m_connectButton, 1, column + 1);
    layout->setColumnStretch(column + 2, 1);
    layout->addWidget(m_settingsButton, 1, column + 3);

    setConnected(false);
    connect(m_connectButton, &QPushButton::clicked, this, [this]() {
        notifyConnectRequested();
    });
    connect(m_settingsButton, &QToolButton::clicked, this, [this]() {
        notifySettingsRequested();
    });
    connect(m_refreshPortsButton, &QToolButton::clicked, this, [this]() {
        notifyRefreshRequested();
    });
    connect(m_dtrCheck, &QAction::toggled, this, [this](bool enabled) {
        notifyDtrChanged(enabled);
    });
    connect(m_rtsCheck, &QAction::toggled, this, [this](bool enabled) {
        notifyRtsChanged(enabled);
    });
    connect(m_baudCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, [this]() {
        notifyConfigChanged();
    });
    connect(m_portCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, [this]() {
        notifyConfigChanged();
    });
    connect(m_portCombo->lineEdit(), &QLineEdit::editingFinished, this, [this]() {
        notifyConfigChanged();
    });
    connect(m_baudCombo->lineEdit(), &QLineEdit::editingFinished, this, [this]() {
        if (!m_baudCombo || m_baudCombo->currentText().trimmed().toInt() <= 0) {
            return;
        }
        notifyConfigChanged();
    });
}

QString SerialToolbar::lineValue(int group) const
{
    const int indexes[] = {m_dataBitsIndex, m_parityIndex, m_stopBitsIndex, m_flowIndex};
    const int index = indexes[group];
    const char *value = lineChoices(group)[index];
    return value ? latin1(value) : QString();
}

void SerialToolbar::setLineValue(int group, const QString &text)
{
    int fallback = 0;
    const char *const *values = lineChoices(group);
    for (int i = 0; values[i]; ++i) {
        if (text == latin1(values[i])) {
            fallback = i;
            break;
        }
    }
    setLineIndex(group, fallback, false);
}

void SerialToolbar::setLineIndex(int group, int index, bool notify)
{
    if (group < 0 || group > 3) {
        return;
    }
    const int count = lineChoiceCount(group);
    if (index < 0 || index >= count) {
        index = 0;
    }
    int *indexes[] = {&m_dataBitsIndex, &m_parityIndex, &m_stopBitsIndex, &m_flowIndex};
    if (*indexes[group] == index) {
        updateLineActions(group);
        updateLineButtonText();
        return;
    }
    *indexes[group] = index;
    updateLineActions(group);
    updateLineButtonText();
    if (notify) {
        notifyConfigChanged();
    }
}

void SerialToolbar::updateLineActions(int group)
{
    if (group < 0 || group > 3) {
        return;
    }
    QAction **groups[] = {m_dataBitsActions, m_parityActions, m_stopBitsActions, m_flowActions};
    const int indexes[] = {m_dataBitsIndex, m_parityIndex, m_stopBitsIndex, m_flowIndex};
    QAction **actions = groups[group];
    for (int i = 0; i < lineChoiceCount(group); ++i) {
        if (!actions[i]) {
            continue;
        }
        const QSignalBlocker blocker(actions[i]);
        actions[i]->setChecked(i == indexes[group]);
    }
}

void SerialToolbar::updateLineButtonText()
{
    if (!m_lineSettingsButton) {
        return;
    }
    QString text = latin1("Line ");
    text += lineValue(0);
    text += QLatin1Char('/');
    text += lineValue(1).left(1);
    text += QLatin1Char('/');
    text += lineValue(2);
    if (lineValue(3) != latin1("None")) {
        text += QLatin1String(" + ");
        text += lineValue(3);
    }
    m_lineSettingsButton->setText(text);
    m_lineSettingsButton->setToolTip(latin1("Data bits / parity / stop bits / flow control / DTR / RTS"));
}

void SerialToolbar::notifyConnectRequested()
{
    if (!m_updating && m_connectCallback) {
        m_connectCallback(m_connectContext);
    }
}

void SerialToolbar::notifyRefreshRequested()
{
    if (!m_updating && m_refreshCallback) {
        m_refreshCallback(m_refreshContext);
    }
}

void SerialToolbar::notifySettingsRequested()
{
    if (!m_updating && m_settingsCallback) {
        m_settingsCallback(m_settingsContext);
    }
}

void SerialToolbar::notifyConfigChanged()
{
    if (!m_updating && m_configChangedCallback) {
        m_configChangedCallback(m_configChangedContext);
    }
}

void SerialToolbar::notifyDtrChanged(bool enabled)
{
    if (!m_updating && m_dtrCallback) {
        m_dtrCallback(m_dtrContext, enabled);
    }
}

void SerialToolbar::notifyRtsChanged(bool enabled)
{
    if (!m_updating && m_rtsCallback) {
        m_rtsCallback(m_rtsContext, enabled);
    }
}
