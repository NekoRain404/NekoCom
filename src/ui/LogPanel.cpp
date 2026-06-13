#include "LogPanel.h"

#include <QCheckBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVariant>
#include <QVBoxLayout>
#include "StringUtils.h"

LogPanel::LogPanel(QWidget *parent)
    : QFrame(parent)
{
    buildUi();
}

void LogPanel::setEnabledChangedCallback(void *context, BoolCallback callback)
{
    m_enabledContext = context;
    m_enabledCallback = callback;
}

void LogPanel::setPathChangedCallback(void *context, TextCallback callback)
{
    m_pathContext = context;
    m_pathCallback = callback;
}

void LogPanel::setLoggingEnabled(bool enabled)
{
    if (!m_saveLogCheck) {
        return;
    }
    const QSignalBlocker blocker(m_saveLogCheck);
    m_saveLogCheck->setChecked(enabled);
}

bool LogPanel::loggingEnabled() const
{
    return m_saveLogCheck && m_saveLogCheck->isChecked();
}

void LogPanel::setPath(const QString &path)
{
    m_path = path;
    if (!m_pathLabel) {
        return;
    }
    const QString display = path.isEmpty() ? QString() : QFileInfo(path).fileName();
    m_pathLabel->setText(display.isEmpty() ? path : display);
    m_pathLabel->setToolTip(path);
}

QString LogPanel::path() const
{
    return m_path;
}

void LogPanel::buildUi()
{
    setObjectName(latin1("p"));
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 5, 10, 5);
    layout->setSpacing(4);

    auto *title = new QLabel(latin1("Log"));
    title->setObjectName(latin1("h"));
    layout->addWidget(title);

    auto *row = new QHBoxLayout;
    m_saveLogCheck = new QCheckBox(latin1("Save log to file"));
    auto *browseButton = new QPushButton(latin1("Browse..."));
    row->addWidget(m_saveLogCheck);
    row->addStretch(1);
    row->addWidget(browseButton);
    layout->addLayout(row);

    m_pathLabel = new QLabel;
    m_pathLabel->setProperty("t", latin1("m"));
    layout->addWidget(m_pathLabel);

    connect(browseButton, &QPushButton::clicked, this, [this]() {
        browseForPath();
    });
    connect(m_saveLogCheck, &QCheckBox::toggled, this, [this](bool enabled) {
        notifyEnabledChanged(enabled);
    });
}

void LogPanel::browseForPath()
{
    const QString path = QFileDialog::getSaveFileName(this, latin1("Choose log file"), m_path);
    if (path.isEmpty()) {
        return;
    }
    setPath(path);
    notifyPathChanged(path);
}

void LogPanel::notifyEnabledChanged(bool enabled)
{
    if (!m_updating && m_enabledCallback) {
        m_enabledCallback(m_enabledContext, enabled);
    }
}

void LogPanel::notifyPathChanged(const QString &path)
{
    if (!m_updating && m_pathCallback) {
        m_pathCallback(m_pathContext, path);
    }
}
