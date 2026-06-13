#pragma once

#include "SerialController.h"

#include <QFrame>

class QAction;
class QComboBox;
class QPushButton;
class QToolButton;

class SerialToolbar : public QFrame
{
public:
    using VoidCallback = void (*)(void *context);
    using BoolCallback = void (*)(void *context, bool enabled);

    explicit SerialToolbar(QWidget *parent = nullptr);

    void setConnectRequestedCallback(void *context, VoidCallback callback);
    void setRefreshRequestedCallback(void *context, VoidCallback callback);
    void setSettingsRequestedCallback(void *context, VoidCallback callback);
    void setConfigChangedCallback(void *context, VoidCallback callback);
    void setDtrChangedCallback(void *context, BoolCallback callback);
    void setRtsChangedCallback(void *context, BoolCallback callback);

    void setPorts(const QList<SerialPortItem> &ports, const QString &fallbackPort);
    QString selectedPortName() const;
    SerialConfig currentConfig() const;
    void setConfig(const SerialConfig &config);
    void setConnected(bool connected);
    void setControlsEditable(bool editable);
    void setDtrChecked(bool enabled);
    void setRtsChecked(bool enabled);
    bool dtrChecked() const;
    bool rtsChecked() const;

private:
    void buildUi();
    QString lineValue(int group) const;
    void setLineValue(int group, const QString &text);
    void setLineIndex(int group, int index, bool notify);
    void updateLineActions(int group);
    void updateLineButtonText();
    void notifyConnectRequested();
    void notifyRefreshRequested();
    void notifySettingsRequested();
    void notifyConfigChanged();
    void notifyDtrChanged(bool enabled);
    void notifyRtsChanged(bool enabled);

    void *m_connectContext = nullptr;
    VoidCallback m_connectCallback = nullptr;
    void *m_refreshContext = nullptr;
    VoidCallback m_refreshCallback = nullptr;
    void *m_settingsContext = nullptr;
    VoidCallback m_settingsCallback = nullptr;
    void *m_configChangedContext = nullptr;
    VoidCallback m_configChangedCallback = nullptr;
    void *m_dtrContext = nullptr;
    BoolCallback m_dtrCallback = nullptr;
    void *m_rtsContext = nullptr;
    BoolCallback m_rtsCallback = nullptr;

    QComboBox *m_portCombo = nullptr;
    QToolButton *m_refreshPortsButton = nullptr;
    QToolButton *m_settingsButton = nullptr;
    QComboBox *m_baudCombo = nullptr;
    QToolButton *m_lineSettingsButton = nullptr;
    QAction *m_dataBitsActions[4] = {};
    QAction *m_parityActions[5] = {};
    QAction *m_stopBitsActions[3] = {};
    QAction *m_flowActions[3] = {};
    QAction *m_dtrCheck = nullptr;
    QAction *m_rtsCheck = nullptr;
    QPushButton *m_connectButton = nullptr;
    int m_dataBitsIndex = 3;
    int m_parityIndex = 0;
    int m_stopBitsIndex = 0;
    int m_flowIndex = 0;
    bool m_updating = false;
};
