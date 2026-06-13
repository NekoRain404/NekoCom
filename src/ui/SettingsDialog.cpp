#include "SettingsDialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QtGlobal>
#include "StringUtils.h"

SettingsDialog::SettingsDialog(const AppSettingsData &settings, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(latin1("NekoCom Settings"));
    resize(560, 420);
    buildUi(settings);
}

AppSettingsData SettingsDialog::settings() const
{
    AppSettingsData data;
    data.theme = m_themeCombo->currentText();
    data.uiScale = m_scaleSpin->value();
    data.terminalFontFamily = m_fontEdit->text();
    data.terminalFontSize = m_fontSizeSpin->value();
    data.autoScroll = m_autoScrollCheck->isChecked();
    data.showTimestamp = m_timestampCheck->isChecked();
    data.wrapLines = m_wrapCheck->isChecked();
    data.receiveHex = m_receiveHexCheck->isChecked();
    data.maxTerminalEntries = m_maxEntriesSpin->value();
    data.defaultLineEnding = m_lineEndingCombo->currentText();
    data.repeatIntervalMs = m_repeatSpin->value();
    data.saveLog = m_saveLogCheck->isChecked();
    data.logPath = m_logPathEdit->text();
    return data;
}

void SettingsDialog::buildUi(const AppSettingsData &settings)
{
    auto *root = new QVBoxLayout(this);
    auto *tabs = new QTabWidget;

    auto *appearance = new QWidget;
    auto *appearanceForm = new QFormLayout(appearance);
    m_themeCombo = new QComboBox;
    m_themeCombo->addItems({latin1("Dark"), latin1("Light"), latin1("Soft")});
    m_themeCombo->setCurrentText(settings.theme);
    m_scaleSpin = new QSpinBox;
    m_scaleSpin->setRange(80, 160);
    m_scaleSpin->setSingleStep(5);
    m_scaleSpin->setSuffix(latin1(" %"));
    m_scaleSpin->setValue(settings.uiScale);
    m_fontEdit = new QLineEdit(settings.terminalFontFamily);
    m_fontSizeSpin = new QSpinBox;
    m_fontSizeSpin->setRange(10, 28);
    m_fontSizeSpin->setValue(settings.terminalFontSize);
    appearanceForm->addRow(latin1("Theme"), m_themeCombo);
    appearanceForm->addRow(latin1("UI scale"), m_scaleSpin);
    appearanceForm->addRow(latin1("Terminal font"), m_fontEdit);
    appearanceForm->addRow(latin1("Terminal font size"), m_fontSizeSpin);
    tabs->addTab(appearance, latin1("Appearance"));

    auto *terminal = new QWidget;
    auto *terminalForm = new QFormLayout(terminal);
    m_autoScrollCheck = new QCheckBox(latin1("Keep terminal scrolled to the newest line"));
    m_timestampCheck = new QCheckBox(latin1("Show timestamps by default"));
    m_wrapCheck = new QCheckBox(latin1("Wrap received lines"));
    m_receiveHexCheck = new QCheckBox(latin1("Show receive pane as hex by default"));
    m_maxEntriesSpin = new QSpinBox;
    m_maxEntriesSpin->setRange(200, 200000);
    m_maxEntriesSpin->setSingleStep(500);
    m_maxEntriesSpin->setValue(settings.maxTerminalEntries);
    m_maxEntriesSpin->setSuffix(latin1(" entries"));
    m_autoScrollCheck->setChecked(settings.autoScroll);
    m_timestampCheck->setChecked(settings.showTimestamp);
    m_wrapCheck->setChecked(settings.wrapLines);
    m_receiveHexCheck->setChecked(settings.receiveHex);
    terminalForm->addRow(m_autoScrollCheck);
    terminalForm->addRow(m_timestampCheck);
    terminalForm->addRow(m_wrapCheck);
    terminalForm->addRow(m_receiveHexCheck);
    terminalForm->addRow(latin1("Terminal buffer"), m_maxEntriesSpin);
    tabs->addTab(terminal, latin1("Terminal"));

    auto *send = new QWidget;
    auto *sendForm = new QFormLayout(send);
    m_lineEndingCombo = new QComboBox;
    m_lineEndingCombo->addItems({latin1("CR & LF (\\r\\n)"), latin1("LF (\\n)"), latin1("CR (\\r)"), latin1("None")});
    m_lineEndingCombo->setCurrentText(settings.defaultLineEnding);
    m_repeatSpin = new QSpinBox;
    m_repeatSpin->setRange(50, 60000);
    m_repeatSpin->setValue(settings.repeatIntervalMs);
    m_repeatSpin->setSuffix(latin1(" ms"));
    sendForm->addRow(latin1("Default line ending"), m_lineEndingCombo);
    sendForm->addRow(latin1("Default repeat interval"), m_repeatSpin);
    tabs->addTab(send, latin1("Send"));

    auto *logging = new QWidget;
    auto *loggingForm = new QFormLayout(logging);
    m_saveLogCheck = new QCheckBox(latin1("Save log to file by default"));
    m_saveLogCheck->setChecked(settings.saveLog);
    m_logPathEdit = new QLineEdit(settings.logPath);
    auto *browseButton = new QPushButton(latin1("Browse..."));
    auto *pathRow = new QWidget;
    auto *pathLayout = new QHBoxLayout(pathRow);
    pathLayout->setContentsMargins(0, 0, 0, 0);
    pathLayout->addWidget(m_logPathEdit, 1);
    pathLayout->addWidget(browseButton);
    loggingForm->addRow(m_saveLogCheck);
    loggingForm->addRow(latin1("Log path"), pathRow);
    tabs->addTab(logging, latin1("Logging"));

    connect(browseButton, &QPushButton::clicked, this, [this]() {
        const QString path = QFileDialog::getSaveFileName(this, latin1("Choose log file"), m_logPathEdit->text());
        if (!path.isEmpty()) {
            m_logPathEdit->setText(path);
        }
    });

    root->addWidget(tabs);
    auto *buttonRow = new QHBoxLayout;
    auto *cancelButton = new QPushButton(latin1("Cancel"));
    auto *okButton = new QPushButton(latin1("OK"));
    okButton->setDefault(true);
    buttonRow->addStretch(1);
    buttonRow->addWidget(cancelButton);
    buttonRow->addWidget(okButton);
    root->addLayout(buttonRow);

    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(okButton, &QPushButton::clicked, this, &QDialog::accept);
}
