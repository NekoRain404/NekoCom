#include "FileTransferPanel.h"

#include "ByteFormat.h"

#include <QGridLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QVariant>
#include "StringUtils.h"

FileTransferPanel::FileTransferPanel(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
    clearTransfer();
}

void FileTransferPanel::setCancelRequestedCallback(void *context, Callback callback)
{
    m_cancelContext = context;
    m_cancelCallback = callback;
}

void FileTransferPanel::setTransfer(const QString &fileName, qint64 queuedBytes, qint64 totalBytes)
{
    if (!m_label || !m_progress) {
        return;
    }
    QString text = fileName.isEmpty() ? latin1("File transfer") : fileName;
    text += QLatin1String("  ");
    text += ByteFormat::byteCount(queuedBytes);
    if (totalBytes > 0) {
        text += QLatin1String(" / ");
        text += ByteFormat::byteCount(totalBytes);
        const int progress = static_cast<int>((queuedBytes * 1000) / totalBytes);
        m_progress->setRange(0, 1000);
        m_progress->setValue(qBound(0, progress, 1000));
    } else {
        m_progress->setRange(0, 0);
    }
    m_label->setText(text);
    setVisible(true);
}

void FileTransferPanel::clearTransfer()
{
    if (m_label) {
        m_label->clear();
    }
    if (m_progress) {
        m_progress->setRange(0, 1000);
        m_progress->setValue(0);
    }
    setVisible(false);
}

QString FileTransferPanel::statusText() const
{
    return m_label ? m_label->text() : QString();
}

int FileTransferPanel::progressValue() const
{
    return m_progress ? m_progress->value() : 0;
}

void FileTransferPanel::buildUi()
{
    auto *layout = new QGridLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setHorizontalSpacing(6);
    layout->setVerticalSpacing(4);

    m_label = new QLabel;
    m_label->setProperty("t", "m");
    m_progress = new QProgressBar;
    m_progress->setTextVisible(false);
    m_progress->setRange(0, 1000);
    m_progress->setFixedHeight(8);
    m_cancelButton = new QPushButton(latin1("Stop"));
    m_cancelButton->setToolTip(latin1("Stop the current file transfer"));

    layout->addWidget(m_label, 0, 0);
    layout->addWidget(m_cancelButton, 0, 1);
    layout->addWidget(m_progress, 1, 0, 1, 2);
    layout->setColumnStretch(0, 1);

    connect(m_cancelButton, &QPushButton::clicked, this, [this]() {
        notifyCancelRequested();
    });
}

void FileTransferPanel::notifyCancelRequested()
{
    if (m_cancelCallback) {
        m_cancelCallback(m_cancelContext);
    }
}
