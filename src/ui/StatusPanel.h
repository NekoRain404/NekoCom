#pragma once

#include <QFrame>

class QLabel;
class QTimer;

class StatusPanel : public QFrame
{
public:
    explicit StatusPanel(QWidget *parent = nullptr);

    void setLeftText(const QString &text);
    void setRightText(const QString &text);
    QString leftText() const;
    QString rightText() const;
    QString messageText() const;
    void showMessage(const QString &message, int timeoutMs = 2200);

private:
    void setLabelTextIfChanged(QLabel *label, const QString &text);

    QLabel *m_left = nullptr;
    QLabel *m_right = nullptr;
    QLabel *m_message = nullptr;
    QTimer *m_messageTimer = nullptr;
};
