#pragma once

#include "AppSettings.h"

#include <QDialog>

class QCheckBox;
class QComboBox;
class QLineEdit;
class QSpinBox;

class SettingsDialog : public QDialog
{
public:
    explicit SettingsDialog(const AppSettingsData &settings, QWidget *parent = nullptr);
    AppSettingsData settings() const;

private:
    void buildUi(const AppSettingsData &settings);

    QComboBox *m_themeCombo = nullptr;
    QSpinBox *m_scaleSpin = nullptr;
    QLineEdit *m_fontEdit = nullptr;
    QSpinBox *m_fontSizeSpin = nullptr;
    QCheckBox *m_autoScrollCheck = nullptr;
    QCheckBox *m_timestampCheck = nullptr;
    QCheckBox *m_wrapCheck = nullptr;
    QCheckBox *m_receiveHexCheck = nullptr;
    QSpinBox *m_maxEntriesSpin = nullptr;
    QComboBox *m_lineEndingCombo = nullptr;
    QSpinBox *m_repeatSpin = nullptr;
    QCheckBox *m_saveLogCheck = nullptr;
    QLineEdit *m_logPathEdit = nullptr;
};
