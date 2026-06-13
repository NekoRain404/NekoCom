#include "StatusPanel.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QTimer>
#include "StringUtils.h"

StatusPanel::StatusPanel(QWidget *parent)
    : QFrame(parent)
{
    setObjectName(latin1("bot"));
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(12, 5, 12, 5);
    layout->setSpacing(10);
    m_left = new QLabel;
    m_right = new QLabel;
    m_message = new QLabel;
    m_message->setObjectName(latin1("msg"));
    m_messageTimer = new QTimer(this);
    m_messageTimer->setSingleShot(true);
    connect(m_messageTimer, &QTimer::timeout, m_message, &QLabel::clear);
    layout->addWidget(m_left, 2);
    layout->addWidget(m_message, 1);
    layout->addWidget(m_right, 2);
}

void StatusPanel::setLeftText(const QString &text)
{
    setLabelTextIfChanged(m_left, text);
}

void StatusPanel::setRightText(const QString &text)
{
    setLabelTextIfChanged(m_right, text);
}

QString StatusPanel::leftText() const
{
    return m_left ? m_left->text() : QString();
}

QString StatusPanel::rightText() const
{
    return m_right ? m_right->text() : QString();
}

QString StatusPanel::messageText() const
{
    return m_message ? m_message->text() : QString();
}

void StatusPanel::showMessage(const QString &message, int timeoutMs)
{
    if (!m_message || !m_messageTimer) {
        return;
    }
    m_message->setText(message);
    m_messageTimer->start(timeoutMs);
}

void StatusPanel::setLabelTextIfChanged(QLabel *label, const QString &text)
{
    if (label && label->text() != text) {
        label->setText(text);
    }
}
