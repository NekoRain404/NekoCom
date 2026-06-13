#include "FileTransferPanel.h"

#include <QtTest>

#include <QProgressBar>
#include <QPushButton>

class FileTransferPanelTest : public QObject
{
    Q_OBJECT

private slots:
    void startsHiddenAndClearsState();
    void displaysFileProgress();
    void clampsProgressAndEmitsCancel();
};

namespace {
struct Probe {
    int cancelRequests = 0;
};

void recordCancel(void *context)
{
    ++static_cast<Probe *>(context)->cancelRequests;
}

QPushButton *stopButtonFor(FileTransferPanel &panel)
{
    const auto buttons = panel.findChildren<QPushButton *>();
    for (QPushButton *button : buttons) {
        if (button->text() == QStringLiteral("Stop")) {
            return button;
        }
    }
    return nullptr;
}
}

void FileTransferPanelTest::startsHiddenAndClearsState()
{
    FileTransferPanel panel;
    QVERIFY(!panel.isVisible());

    panel.setTransfer(QStringLiteral("firmware.bin"), 512, 1024);
    panel.show();
    QVERIFY(panel.isVisible());

    panel.clearTransfer();
    QVERIFY(!panel.isVisible());
    QCOMPARE(panel.statusText(), QString());
    QCOMPARE(panel.progressValue(), 0);
}

void FileTransferPanelTest::displaysFileProgress()
{
    FileTransferPanel panel;
    panel.setTransfer(QStringLiteral("firmware.bin"), 1536, 4096);

    QCOMPARE(panel.statusText(), QStringLiteral("firmware.bin  1.5 KB / 4.0 KB"));
    QCOMPARE(panel.progressValue(), 375);
}

void FileTransferPanelTest::clampsProgressAndEmitsCancel()
{
    FileTransferPanel panel;
    Probe probe;
    panel.setCancelRequestedCallback(&probe, recordCancel);
    panel.setTransfer(QString(), 2048, 1024);

    QCOMPARE(panel.statusText(), QStringLiteral("File transfer  2.0 KB / 1.0 KB"));
    QCOMPARE(panel.progressValue(), 1000);

    auto *button = stopButtonFor(panel);
    QVERIFY(button);
    button->click();
    QCOMPARE(probe.cancelRequests, 1);
}

QTEST_MAIN(FileTransferPanelTest)
#include "FileTransferPanelTest.moc"
