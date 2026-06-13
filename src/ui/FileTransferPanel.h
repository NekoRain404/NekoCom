#pragma once

#include <QWidget>

class QLabel;
class QProgressBar;
class QPushButton;

class FileTransferPanel : public QWidget
{
public:
    using Callback = void (*)(void *context);

    explicit FileTransferPanel(QWidget *parent = nullptr);

    void setCancelRequestedCallback(void *context, Callback callback);
    void setTransfer(const QString &fileName, qint64 queuedBytes, qint64 totalBytes);
    void clearTransfer();
    QString statusText() const;
    int progressValue() const;

private:
    void buildUi();
    void notifyCancelRequested();

    void *m_cancelContext = nullptr;
    Callback m_cancelCallback = nullptr;
    QLabel *m_label = nullptr;
    QProgressBar *m_progress = nullptr;
    QPushButton *m_cancelButton = nullptr;
};
