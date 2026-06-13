#include "StatusPanel.h"

#include <QtTest>

class StatusPanelTest : public QObject
{
    Q_OBJECT

private slots:
    void updatesLeftRightAndMessage();
    void clearsTransientMessage();
};

void StatusPanelTest::updatesLeftRightAndMessage()
{
    StatusPanel panel;
    panel.setLeftText(QStringLiteral("Disconnected COM1"));
    panel.setRightText(QStringLiteral("RX: 0 B"));
    panel.showMessage(QStringLiteral("Ready"), 1000);

    QCOMPARE(panel.leftText(), QStringLiteral("Disconnected COM1"));
    QCOMPARE(panel.rightText(), QStringLiteral("RX: 0 B"));
    QCOMPARE(panel.messageText(), QStringLiteral("Ready"));
}

void StatusPanelTest::clearsTransientMessage()
{
    StatusPanel panel;
    panel.showMessage(QStringLiteral("Short"), 1);
    QTRY_COMPARE(panel.messageText(), QString());
}

QTEST_MAIN(StatusPanelTest)
#include "StatusPanelTest.moc"
