#include "SendPanel.h"

#include <QtTest>

#include <QComboBox>
#include <QCheckBox>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QRadioButton>
#include <QTabWidget>
#include <QTextEdit>

class SendPanelTest : public QObject
{
    Q_OBJECT

private slots:
    void sendsTextWithoutTrimming();
    void sendsLineEndingWithoutText();
    void disablesEmptyTextWhenLineEndingIsNone();
    void sendsFlexibleHexInput();
    void rejectsHexWithoutBytes();
    void rejectsOversizedDirectTextPayload();
    void keepsInputWhenSendIsRejected();
    void updatesPayloadInfoAndErrorRole();
    void inputLayoutKeepsStatusReadable();
    void showsActionableInputStatus();
    void repeatSendDoesNotRewriteHistory();
    void stopsRepeatTimerAfterRejectedSend();
    void clearHistoryUpdatesPanelState();
    void historySendDoesNotOverwriteDraft();
    void macroSendWithoutSelectionDoesNotSendInput();
    void macroSendDoesNotOverwriteDraft();
    void removingMacroKeepsAdjacentSelection();
    void tabLabelsShowListCounts();
    void fileQueueStatusExplainsNextAction();
    void fileActionsTrackConnectionState();
    void queuedFileSendRequiresConnection();
    void keepsFileQueueBoundedAndUnique();
    void removingQueuedFileKeepsAdjacentSelection();
    void clearingQueuedFilesUpdatesActions();
};

namespace {
struct SendProbe {
    int sends = 0;
    QByteArray payload;
    QString label;
    bool accept = true;
    bool acceptFirstOnly = false;
};

struct TextProbe {
    int calls = 0;
    QString text;
};

QTextEdit *inputFor(SendPanel &panel)
{
    return panel.findChild<QTextEdit *>();
}

QLabel *payloadInfoFor(SendPanel &panel)
{
    const auto labels = panel.findChildren<QLabel *>();
    for (QLabel *label : labels) {
        if (label->property("t").isValid() && label->text().endsWith(QStringLiteral(" B"))) {
            return label;
        }
    }
    return nullptr;
}

QLabel *inputStatusFor(SendPanel &panel)
{
    const auto labels = panel.findChildren<QLabel *>();
    for (QLabel *label : labels) {
        const QString text = label->text();
        if (text.startsWith(QStringLiteral("Disconnected:"))
            || text.startsWith(QStringLiteral("Ready to send"))
            || text.startsWith(QStringLiteral("Repeat enabled"))
            || text.startsWith(QStringLiteral("Enter text"))
            || text == QStringLiteral("Odd hex digits")) {
            return label;
        }
    }
    return nullptr;
}

QRadioButton *radioFor(SendPanel &panel, const QString &text)
{
    const auto buttons = panel.findChildren<QRadioButton *>();
    for (QRadioButton *button : buttons) {
        if (button->text() == text) {
            return button;
        }
    }
    return nullptr;
}

QListWidget *listForTab(SendPanel &panel, const QString &tabText)
{
    auto *tabs = panel.findChild<QTabWidget *>();
    if (!tabs) {
        return nullptr;
    }
    for (int i = 0; i < tabs->count(); ++i) {
        if (tabs->tabText(i).startsWith(tabText)) {
            return tabs->widget(i)->findChild<QListWidget *>();
        }
    }
    return nullptr;
}

QPushButton *sendButtonFor(SendPanel &panel)
{
    const auto buttons = panel.findChildren<QPushButton *>();
    for (QPushButton *button : buttons) {
        if (button->text() == QStringLiteral("Send") && button->toolTip().contains(QStringLiteral("Ctrl+Enter"))) {
            return button;
        }
    }
    return nullptr;
}

QPushButton *macroSendButtonFor(SendPanel &panel)
{
    auto *macros = listForTab(panel, QStringLiteral("Macros"));
    if (!macros || !macros->parentWidget()) {
        return nullptr;
    }
    const auto buttons = macros->parentWidget()->findChildren<QPushButton *>();
    for (QPushButton *button : buttons) {
        if (button->text() == QStringLiteral("Send")) {
            return button;
        }
    }
    return nullptr;
}

QPushButton *macroButtonFor(SendPanel &panel, const QString &text)
{
    auto *macros = listForTab(panel, QStringLiteral("Macros"));
    if (!macros || !macros->parentWidget()) {
        return nullptr;
    }
    const auto buttons = macros->parentWidget()->findChildren<QPushButton *>();
    for (QPushButton *button : buttons) {
        if (button->text() == text) {
            return button;
        }
    }
    return nullptr;
}

QPushButton *historyButtonFor(SendPanel &panel, const QString &text)
{
    auto *history = listForTab(panel, QStringLiteral("History"));
    if (!history || !history->parentWidget()) {
        return nullptr;
    }
    const auto buttons = history->parentWidget()->findChildren<QPushButton *>();
    for (QPushButton *button : buttons) {
        if (button->text() == text) {
            return button;
        }
    }
    return nullptr;
}

QPushButton *buttonForText(SendPanel &panel, const QString &text)
{
    const auto buttons = panel.findChildren<QPushButton *>();
    for (QPushButton *button : buttons) {
        if (button->text() == text) {
            return button;
        }
    }
    return nullptr;
}

QPushButton *fileTabButtonFor(SendPanel &panel, const QString &text)
{
    auto *files = listForTab(panel, QStringLiteral("Files"));
    if (!files || !files->parentWidget()) {
        return nullptr;
    }
    const auto buttons = files->parentWidget()->findChildren<QPushButton *>();
    for (QPushButton *button : buttons) {
        if (button->text() == text) {
            return button;
        }
    }
    return nullptr;
}

QLabel *queueStatusFor(SendPanel &panel)
{
    const auto labels = panel.findChildren<QLabel *>();
    for (QLabel *label : labels) {
        const QString text = label->text();
        if (text.startsWith(QStringLiteral("No queued files"))
            || text.contains(QStringLiteral("file queued"))) {
            return label;
        }
    }
    return nullptr;
}

QTabWidget *tabsFor(SendPanel &panel)
{
    return panel.findChild<QTabWidget *>();
}

void captureSend(void *context, const QByteArray &payload, const QString &label, bool *accepted)
{
    auto *probe = static_cast<SendProbe *>(context);
    ++probe->sends;
    probe->payload = payload;
    probe->label = label;
    *accepted = probe->acceptFirstOnly ? probe->sends == 1 : probe->accept;
}

void countHistory(void *context, const QStringList &)
{
    ++*static_cast<int *>(context);
}

void captureText(void *context, const QString &text)
{
    auto *probe = static_cast<TextProbe *>(context);
    ++probe->calls;
    probe->text = text;
}
}

void SendPanelTest::sendsTextWithoutTrimming()
{
    AppSettingsData settings;
    SendPanel panel(settings);
    panel.setConnected(true);

    auto *input = inputFor(panel);
    QPushButton *sendButton = sendButtonFor(panel);
    QVERIFY(input);
    QVERIFY(sendButton);

    SendProbe send;
    panel.setSendRequestedCallback(&send, captureSend);

    input->setPlainText(QStringLiteral(" A "));
    QVERIFY(sendButton->isEnabled());
    QTest::mouseClick(sendButton, Qt::LeftButton);

    QCOMPARE(send.payload, QByteArray(" A \r\n"));
    QCOMPARE(send.label, QStringLiteral(" A "));
}

void SendPanelTest::sendsLineEndingWithoutText()
{
    AppSettingsData settings;
    SendPanel panel(settings);
    panel.setConnected(true);

    auto *input = inputFor(panel);
    QPushButton *sendButton = sendButtonFor(panel);
    QVERIFY(input);
    QVERIFY(sendButton);

    SendProbe send;
    send.payload = QByteArray("unchanged");
    send.label = QStringLiteral("unchanged");
    panel.setSendRequestedCallback(&send, captureSend);

    input->clear();
    QVERIFY(sendButton->isEnabled());
    QTest::mouseClick(sendButton, Qt::LeftButton);

    QCOMPARE(send.payload, QByteArray("\r\n"));
    QCOMPARE(send.label, QStringLiteral("CR & LF (\\r\\n)"));
}

void SendPanelTest::disablesEmptyTextWhenLineEndingIsNone()
{
    AppSettingsData settings;
    settings.defaultLineEnding = QStringLiteral("None");
    SendPanel panel(settings);
    panel.setConnected(true);

    auto *input = inputFor(panel);
    QPushButton *sendButton = sendButtonFor(panel);
    QVERIFY(input);
    QVERIFY(sendButton);

    input->clear();
    QVERIFY(!sendButton->isEnabled());
}

void SendPanelTest::sendsFlexibleHexInput()
{
    AppSettingsData settings;
    SendPanel panel(settings);
    panel.setConnected(true);

    auto *input = inputFor(panel);
    auto *hexMode = radioFor(panel, QStringLiteral("Hex"));
    QPushButton *sendButton = sendButtonFor(panel);
    QVERIFY(input);
    QVERIFY(hexMode);
    QVERIFY(sendButton);

    SendProbe send;
    panel.setSendRequestedCallback(&send, captureSend);

    hexMode->setChecked(true);
    input->setPlainText(QStringLiteral("0xA5, \\x5a-00"));
    QVERIFY(sendButton->isEnabled());
    QTest::mouseClick(sendButton, Qt::LeftButton);

    QCOMPARE(send.payload, QByteArray::fromHex("a55a00"));
}

void SendPanelTest::rejectsHexWithoutBytes()
{
    AppSettingsData settings;
    SendPanel panel(settings);
    panel.setConnected(true);

    auto *input = inputFor(panel);
    auto *hexMode = radioFor(panel, QStringLiteral("Hex"));
    QPushButton *sendButton = sendButtonFor(panel);
    QVERIFY(input);
    QVERIFY(hexMode);
    QVERIFY(sendButton);

    hexMode->setChecked(true);
    input->setPlainText(QStringLiteral("0x"));
    QVERIFY(!sendButton->isEnabled());
}

void SendPanelTest::rejectsOversizedDirectTextPayload()
{
    AppSettingsData settings;
    settings.defaultLineEnding = QStringLiteral("None");
    SendPanel panel(settings);
    panel.setConnected(true);

    auto *input = inputFor(panel);
    auto *payloadInfo = payloadInfoFor(panel);
    QPushButton *sendButton = sendButtonFor(panel);
    QVERIFY(input);
    QVERIFY(payloadInfo);
    QVERIFY(sendButton);

    SendProbe send;
    panel.setSendRequestedCallback(&send, captureSend);

    input->setPlainText(QString(1024 * 1024 + 1, QLatin1Char('A')));

    QVERIFY(!sendButton->isEnabled());
    QCOMPARE(payloadInfo->text(), QStringLiteral("Payload exceeds 1 MiB"));
    QCOMPARE(payloadInfo->property("t").toString(), QStringLiteral("e"));
    QTest::mouseClick(sendButton, Qt::LeftButton);
    QCOMPARE(send.sends, 0);
}

void SendPanelTest::keepsInputWhenSendIsRejected()
{
    AppSettingsData settings;
    settings.defaultLineEnding = QStringLiteral("None");
    SendPanel panel(settings);
    panel.setConnected(true);

    auto *input = inputFor(panel);
    QPushButton *sendButton = sendButtonFor(panel);
    QVERIFY(input);
    QVERIFY(sendButton);

    SendProbe send;
    send.accept = false;
    int historyChanges = 0;
    panel.setSendRequestedCallback(&send, captureSend);
    panel.setHistoryChangedCallback(&historyChanges, countHistory);

    input->setPlainText(QStringLiteral("AT+FAIL"));
    QVERIFY(sendButton->isEnabled());
    QTest::mouseClick(sendButton, Qt::LeftButton);

    QCOMPARE(send.sends, 1);
    QCOMPARE(input->toPlainText(), QStringLiteral("AT+FAIL"));
    QVERIFY(panel.history().isEmpty());
    QCOMPARE(historyChanges, 0);
}

void SendPanelTest::updatesPayloadInfoAndErrorRole()
{
    AppSettingsData settings;
    settings.defaultLineEnding = QStringLiteral("None");
    SendPanel panel(settings);

    auto *input = inputFor(panel);
    auto *hexMode = radioFor(panel, QStringLiteral("Hex"));
    auto *payloadInfo = payloadInfoFor(panel);
    QVERIFY(input);
    QVERIFY(hexMode);
    QVERIFY(payloadInfo);

    input->setPlainText(QStringLiteral("ABC"));
    QCOMPARE(payloadInfo->text(), QStringLiteral("3 B"));
    QCOMPARE(payloadInfo->property("t").toString(), QStringLiteral("m"));

    hexMode->setChecked(true);
    input->setPlainText(QStringLiteral("A"));
    QCOMPARE(payloadInfo->text(), QStringLiteral("Odd hex digits"));
    QCOMPARE(payloadInfo->property("t").toString(), QStringLiteral("e"));
}

void SendPanelTest::inputLayoutKeepsStatusReadable()
{
    AppSettingsData settings;
    SendPanel panel(settings);

    auto *input = inputFor(panel);
    auto *status = inputStatusFor(panel);
    auto *queueStatus = queueStatusFor(panel);
    QVERIFY(input);
    QVERIFY(status);
    QVERIFY(queueStatus);

    QVERIFY(input->minimumHeight() >= 140);
    QVERIFY(status->wordWrap());
    QVERIFY(queueStatus->wordWrap());
    QVERIFY(status->minimumHeight() >= 20);
    QVERIFY(queueStatus->minimumHeight() >= 34);
}

void SendPanelTest::showsActionableInputStatus()
{
    AppSettingsData settings;
    settings.defaultLineEnding = QStringLiteral("None");
    SendPanel panel(settings);

    auto *input = inputFor(panel);
    auto *hexMode = radioFor(panel, QStringLiteral("Hex"));
    auto *status = inputStatusFor(panel);
    QCheckBox *repeatCheck = nullptr;
    const auto checks = panel.findChildren<QCheckBox *>();
    for (QCheckBox *check : checks) {
        if (check->text() == QStringLiteral("Repeat")) {
            repeatCheck = check;
            break;
        }
    }
    QVERIFY(input);
    QVERIFY(hexMode);
    QVERIFY(status);
    QVERIFY(repeatCheck);

    QVERIFY(status->text().startsWith(QStringLiteral("Disconnected:")));

    panel.setConnected(true);
    QCOMPARE(status->text(), QStringLiteral("Enter text, HEX bytes, or choose a line ending to send"));

    input->setPlainText(QStringLiteral("AT"));
    QCOMPARE(status->text(), QStringLiteral("Ready to send 2 B"));

    repeatCheck->setChecked(true);
    QVERIFY(status->text().startsWith(QStringLiteral("Repeat enabled every ")));

    hexMode->setChecked(true);
    input->setPlainText(QStringLiteral("A"));
    QCOMPARE(status->text(), QStringLiteral("Odd hex digits"));
    QCOMPARE(status->property("t").toString(), QStringLiteral("e"));
}

void SendPanelTest::repeatSendDoesNotRewriteHistory()
{
    AppSettingsData settings;
    settings.defaultLineEnding = QStringLiteral("None");
    settings.repeatIntervalMs = 50;
    SendPanel panel(settings);
    panel.setConnected(true);

    auto *input = inputFor(panel);
    QPushButton *sendButton = sendButtonFor(panel);
    QCheckBox *repeatCheck = nullptr;
    const auto checks = panel.findChildren<QCheckBox *>();
    for (QCheckBox *check : checks) {
        if (check->text() == QStringLiteral("Repeat")) {
            repeatCheck = check;
            break;
        }
    }
    QVERIFY(input);
    QVERIFY(sendButton);
    QVERIFY(repeatCheck);

    SendProbe send;
    int historyChanges = 0;
    panel.setSendRequestedCallback(&send, captureSend);
    panel.setHistoryChangedCallback(&historyChanges, countHistory);

    repeatCheck->setChecked(true);
    input->setPlainText(QStringLiteral("AT"));
    QTest::mouseClick(sendButton, Qt::LeftButton);
    QTRY_VERIFY(send.sends >= 2);

    QCOMPARE(panel.history(), QStringList({QStringLiteral("AT")}));
    QCOMPARE(historyChanges, 1);
}

void SendPanelTest::stopsRepeatTimerAfterRejectedSend()
{
    AppSettingsData settings;
    settings.defaultLineEnding = QStringLiteral("None");
    settings.repeatIntervalMs = 50;
    SendPanel panel(settings);
    panel.setConnected(true);

    auto *input = inputFor(panel);
    QPushButton *sendButton = sendButtonFor(panel);
    QCheckBox *repeatCheck = nullptr;
    const auto checks = panel.findChildren<QCheckBox *>();
    for (QCheckBox *check : checks) {
        if (check->text() == QStringLiteral("Repeat")) {
            repeatCheck = check;
            break;
        }
    }
    QVERIFY(input);
    QVERIFY(sendButton);
    QVERIFY(repeatCheck);

    SendProbe send;
    send.acceptFirstOnly = true;
    panel.setSendRequestedCallback(&send, captureSend);

    repeatCheck->setChecked(true);
    input->setPlainText(QStringLiteral("AT"));
    QTest::mouseClick(sendButton, Qt::LeftButton);
    QTRY_COMPARE(send.sends, 2);
    QTest::qWait(120);
    QCOMPARE(send.sends, 2);
    QCOMPARE(input->toPlainText(), QStringLiteral("AT"));
}

void SendPanelTest::clearHistoryUpdatesPanelState()
{
    AppSettingsData settings;
    settings.defaultLineEnding = QStringLiteral("None");
    SendPanel panel(settings);
    panel.setConnected(true);

    auto *input = inputFor(panel);
    QPushButton *sendButton = sendButtonFor(panel);
    QPushButton *clearHistoryButton = historyButtonFor(panel, QStringLiteral("Clear history"));
    QVERIFY(input);
    QVERIFY(sendButton);
    QVERIFY(clearHistoryButton);

    SendProbe send;
    int historyChanges = 0;
    panel.setSendRequestedCallback(&send, captureSend);
    panel.setHistoryChangedCallback(&historyChanges, countHistory);

    input->setPlainText(QStringLiteral("AT"));
    QTest::mouseClick(sendButton, Qt::LeftButton);
    QCOMPARE(panel.history(), QStringList({QStringLiteral("AT")}));

    QTest::mouseClick(clearHistoryButton, Qt::LeftButton);
    QVERIFY(panel.history().isEmpty());
    QCOMPARE(historyChanges, 2);
}

void SendPanelTest::historySendDoesNotOverwriteDraft()
{
    AppSettingsData settings;
    settings.defaultLineEnding = QStringLiteral("None");
    SendPanel panel(settings);
    panel.setConnected(true);
    panel.setHistory({
        QStringLiteral("AT+OLD"),
        QStringLiteral("AT+OLDER"),
    });

    auto *input = inputFor(panel);
    auto *history = listForTab(panel, QStringLiteral("History"));
    QPushButton *historySendButton = historyButtonFor(panel, QStringLiteral("Send"));
    QVERIFY(input);
    QVERIFY(history);
    QVERIFY(historySendButton);

    SendProbe send;
    int historyChanges = 0;
    panel.setSendRequestedCallback(&send, captureSend);
    panel.setHistoryChangedCallback(&historyChanges, countHistory);

    input->setPlainText(QStringLiteral("DRAFT"));
    history->setCurrentRow(0);
    QTest::mouseClick(historySendButton, Qt::LeftButton);

    QCOMPARE(send.sends, 1);
    QCOMPARE(send.payload, QByteArray("AT+OLD"));
    QCOMPARE(input->toPlainText(), QStringLiteral("DRAFT"));
    QCOMPARE(panel.history(), QStringList({QStringLiteral("AT+OLD"), QStringLiteral("AT+OLDER")}));
    QCOMPARE(historyChanges, 0);
}

void SendPanelTest::macroSendWithoutSelectionDoesNotSendInput()
{
    AppSettingsData settings;
    settings.defaultLineEnding = QStringLiteral("None");
    SendPanel panel(settings);
    panel.setConnected(true);

    auto *input = inputFor(panel);
    auto *macros = listForTab(panel, QStringLiteral("Macros"));
    QPushButton *macroSendButton = macroSendButtonFor(panel);
    QVERIFY(input);
    QVERIFY(macros);
    QVERIFY(macroSendButton);

    panel.setMacros({QStringLiteral("AT+MACRO")});
    macros->clearSelection();
    macros->setCurrentRow(-1);
    input->setPlainText(QStringLiteral("STALE"));

    SendProbe send;
    panel.setSendRequestedCallback(&send, captureSend);

    QVERIFY(!macroSendButton->isEnabled());
    macroSendButton->setEnabled(true);
    QTest::mouseClick(macroSendButton, Qt::LeftButton);

    QCOMPARE(send.sends, 0);
    QCOMPARE(input->toPlainText(), QStringLiteral("STALE"));
}

void SendPanelTest::macroSendDoesNotOverwriteDraft()
{
    AppSettingsData settings;
    settings.defaultLineEnding = QStringLiteral("None");
    SendPanel panel(settings);
    panel.setConnected(true);

    auto *input = inputFor(panel);
    auto *macros = listForTab(panel, QStringLiteral("Macros"));
    QPushButton *macroSendButton = macroSendButtonFor(panel);
    QVERIFY(input);
    QVERIFY(macros);
    QVERIFY(macroSendButton);

    panel.setMacros({QStringLiteral("AT+MACRO")});
    macros->setCurrentRow(0);
    input->setPlainText(QStringLiteral("DRAFT"));

    SendProbe send;
    int historyChanges = 0;
    panel.setSendRequestedCallback(&send, captureSend);
    panel.setHistoryChangedCallback(&historyChanges, countHistory);

    QTest::mouseClick(macroSendButton, Qt::LeftButton);

    QCOMPARE(send.sends, 1);
    QCOMPARE(send.payload, QByteArray("AT+MACRO"));
    QCOMPARE(input->toPlainText(), QStringLiteral("DRAFT"));
    QCOMPARE(panel.history(), QStringList({QStringLiteral("AT+MACRO")}));
    QCOMPARE(historyChanges, 1);
}

void SendPanelTest::removingMacroKeepsAdjacentSelection()
{
    AppSettingsData settings;
    SendPanel panel(settings);

    auto *macros = listForTab(panel, QStringLiteral("Macros"));
    QPushButton *removeMacroButton = macroButtonFor(panel, QStringLiteral("Remove"));
    QPushButton *loadMacroButton = macroButtonFor(panel, QStringLiteral("Load"));
    QVERIFY(macros);
    QVERIFY(removeMacroButton);
    QVERIFY(loadMacroButton);

    panel.setMacros({
        QStringLiteral("AT+A"),
        QStringLiteral("AT+B"),
        QStringLiteral("AT+C"),
    });
    macros->setCurrentRow(1);

    QTest::mouseClick(removeMacroButton, Qt::LeftButton);
    QCOMPARE(panel.macros(), QStringList({QStringLiteral("AT+A"), QStringLiteral("AT+C")}));
    QCOMPARE(macros->currentRow(), 1);
    QCOMPARE(macros->currentItem()->text(), QStringLiteral("AT+C"));
    QVERIFY(loadMacroButton->isEnabled());

    QTest::mouseClick(removeMacroButton, Qt::LeftButton);
    QCOMPARE(panel.macros(), QStringList({QStringLiteral("AT+A")}));
    QCOMPARE(macros->currentRow(), 0);
    QVERIFY(loadMacroButton->isEnabled());

    QTest::mouseClick(removeMacroButton, Qt::LeftButton);
    QVERIFY(panel.macros().isEmpty());
    QCOMPARE(macros->currentRow(), -1);
    QVERIFY(!loadMacroButton->isEnabled());
    QVERIFY(!removeMacroButton->isEnabled());
}

void SendPanelTest::tabLabelsShowListCounts()
{
    AppSettingsData settings;
    settings.defaultLineEnding = QStringLiteral("None");
    SendPanel panel(settings);
    panel.setHistory({
        QStringLiteral("AT+A"),
        QStringLiteral("AT+B"),
    });
    panel.setMacros({
        QStringLiteral("AT+M"),
    });
    panel.addFileToQueue(QStringLiteral("/tmp/a.bin"));
    panel.addFileToQueue(QStringLiteral("/tmp/b.bin"));
    auto *tabs = tabsFor(panel);
    QVERIFY(tabs);

    QStringList labels;
    for (int i = 0; i < tabs->count(); ++i) {
        labels.append(tabs->tabText(i));
    }

    QVERIFY(labels.contains(QStringLiteral("Input")));
    QVERIFY(labels.contains(QStringLiteral("Macros (1)")));
    QVERIFY(labels.contains(QStringLiteral("History (2)")));
    QVERIFY(labels.contains(QStringLiteral("Files (2)")));
}

void SendPanelTest::fileQueueStatusExplainsNextAction()
{
    AppSettingsData settings;
    SendPanel panel(settings);
    auto *status = queueStatusFor(panel);
    QVERIFY(status);
    QCOMPARE(status->text(), QStringLiteral("No queued files; add files now, then send after connecting"));

    panel.addFileToQueue(QStringLiteral("/tmp/firmware.bin"));
    QCOMPARE(status->text(), QStringLiteral("1 file queued; connect before sending"));

    panel.setConnected(true);
    QCOMPARE(status->text(), QStringLiteral("1 file queued"));
}

void SendPanelTest::fileActionsTrackConnectionState()
{
    AppSettingsData settings;
    SendPanel panel(settings);

    QPushButton *sendFileButton = buttonForText(panel, QStringLiteral("Send file"));
    QPushButton *queueFileButton = buttonForText(panel, QStringLiteral("Queue"));
    QPushButton *addQueuedButton = fileTabButtonFor(panel, QStringLiteral("Add file..."));
    QPushButton *sendQueuedButton = fileTabButtonFor(panel, QStringLiteral("Send selected"));
    QPushButton *removeQueuedButton = fileTabButtonFor(panel, QStringLiteral("Remove"));
    auto *files = listForTab(panel, QStringLiteral("Files"));
    QVERIFY(sendFileButton);
    QVERIFY(queueFileButton);
    QVERIFY(addQueuedButton);
    QVERIFY(sendQueuedButton);
    QVERIFY(removeQueuedButton);
    QVERIFY(files);

    QVERIFY(queueFileButton->isEnabled());
    QVERIFY(addQueuedButton->isEnabled());
    QVERIFY(!sendFileButton->isEnabled());
    QVERIFY(!sendQueuedButton->isEnabled());
    QVERIFY(!removeQueuedButton->isEnabled());

    panel.addFileToQueue(QStringLiteral("/tmp/firmware.bin"));
    QCOMPARE(files->currentRow(), 0);
    QVERIFY(!sendFileButton->isEnabled());
    QVERIFY(!sendQueuedButton->isEnabled());
    QVERIFY(removeQueuedButton->isEnabled());

    panel.setConnected(true);
    QVERIFY(sendFileButton->isEnabled());
    QVERIFY(sendQueuedButton->isEnabled());

    files->clearSelection();
    files->setCurrentRow(-1);
    QVERIFY(sendFileButton->isEnabled());
    QVERIFY(!sendQueuedButton->isEnabled());
    QVERIFY(!removeQueuedButton->isEnabled());
}

void SendPanelTest::queuedFileSendRequiresConnection()
{
    AppSettingsData settings;
    SendPanel panel(settings);

    QPushButton *sendQueuedButton = fileTabButtonFor(panel, QStringLiteral("Send selected"));
    auto *files = listForTab(panel, QStringLiteral("Files"));
    QVERIFY(sendQueuedButton);
    QVERIFY(files);

    TextProbe fileProbe;
    TextProbe statusProbe;
    panel.setSendFileRequestedCallback(&fileProbe, captureText);
    panel.setStatusMessageCallback(&statusProbe, captureText);

    panel.addFileToQueue(QStringLiteral("/tmp/firmware.bin"));
    QVERIFY(!sendQueuedButton->isEnabled());
    sendQueuedButton->setEnabled(true);
    QTest::mouseClick(sendQueuedButton, Qt::LeftButton);
    QCOMPARE(fileProbe.calls, 0);
    QCOMPARE(statusProbe.text, QStringLiteral("Connect before sending files"));

    panel.setConnected(true);
    QTest::mouseClick(sendQueuedButton, Qt::LeftButton);
    QCOMPARE(fileProbe.calls, 1);
    QCOMPARE(fileProbe.text, QStringLiteral("/tmp/firmware.bin"));
}

void SendPanelTest::keepsFileQueueBoundedAndUnique()
{
    AppSettingsData settings;
    SendPanel panel(settings);

    auto *files = listForTab(panel, QStringLiteral("Files"));
    QVERIFY(files);

    for (int i = 0; i < 26; ++i) {
        panel.addFileToQueue(QStringLiteral("/tmp/file-%1.bin").arg(i));
    }
    QCOMPARE(files->count(), 24);
    QCOMPARE(files->item(0)->data(Qt::UserRole).toString(), QStringLiteral("/tmp/file-25.bin"));
    QCOMPARE(files->item(files->count() - 1)->data(Qt::UserRole).toString(), QStringLiteral("/tmp/file-2.bin"));

    panel.addFileToQueue(QStringLiteral("/tmp/file-12.bin"));
    QCOMPARE(files->count(), 24);
    QCOMPARE(files->item(0)->data(Qt::UserRole).toString(), QStringLiteral("/tmp/file-12.bin"));
    int matches = 0;
    for (int row = 0; row < files->count(); ++row) {
        if (files->item(row)->data(Qt::UserRole).toString() == QStringLiteral("/tmp/file-12.bin")) {
            ++matches;
        }
    }
    QCOMPARE(matches, 1);
}

void SendPanelTest::removingQueuedFileKeepsAdjacentSelection()
{
    AppSettingsData settings;
    SendPanel panel(settings);
    panel.setConnected(true);

    auto *files = listForTab(panel, QStringLiteral("Files"));
    QPushButton *sendQueuedButton = fileTabButtonFor(panel, QStringLiteral("Send selected"));
    QPushButton *removeQueuedButton = fileTabButtonFor(panel, QStringLiteral("Remove"));
    QVERIFY(files);
    QVERIFY(sendQueuedButton);
    QVERIFY(removeQueuedButton);

    panel.addFileToQueue(QStringLiteral("/tmp/a.bin"));
    panel.addFileToQueue(QStringLiteral("/tmp/b.bin"));
    panel.addFileToQueue(QStringLiteral("/tmp/c.bin"));
    QCOMPARE(files->count(), 3);

    files->setCurrentRow(1);
    QTest::mouseClick(removeQueuedButton, Qt::LeftButton);
    QCOMPARE(files->count(), 2);
    QCOMPARE(files->currentRow(), 1);
    QCOMPARE(files->currentItem()->data(Qt::UserRole).toString(), QStringLiteral("/tmp/a.bin"));
    QVERIFY(sendQueuedButton->isEnabled());
    QVERIFY(removeQueuedButton->isEnabled());

    QTest::mouseClick(removeQueuedButton, Qt::LeftButton);
    QCOMPARE(files->count(), 1);
    QCOMPARE(files->currentRow(), 0);
    QCOMPARE(files->currentItem()->data(Qt::UserRole).toString(), QStringLiteral("/tmp/c.bin"));
    QVERIFY(sendQueuedButton->isEnabled());

    QTest::mouseClick(removeQueuedButton, Qt::LeftButton);
    QCOMPARE(files->count(), 0);
    QCOMPARE(files->currentRow(), -1);
    QVERIFY(!sendQueuedButton->isEnabled());
    QVERIFY(!removeQueuedButton->isEnabled());
}

void SendPanelTest::clearingQueuedFilesUpdatesActions()
{
    AppSettingsData settings;
    SendPanel panel(settings);
    panel.setConnected(true);

    auto *files = listForTab(panel, QStringLiteral("Files"));
    QPushButton *sendQueuedButton = fileTabButtonFor(panel, QStringLiteral("Send selected"));
    QPushButton *clearQueuedButton = fileTabButtonFor(panel, QStringLiteral("Clear"));
    QVERIFY(files);
    QVERIFY(sendQueuedButton);
    QVERIFY(clearQueuedButton);

    panel.addFileToQueue(QStringLiteral("/tmp/a.bin"));
    panel.addFileToQueue(QStringLiteral("/tmp/b.bin"));
    QCOMPARE(files->count(), 2);
    QVERIFY(sendQueuedButton->isEnabled());
    QVERIFY(clearQueuedButton->isEnabled());

    QTest::mouseClick(clearQueuedButton, Qt::LeftButton);
    QCOMPARE(files->count(), 0);
    QCOMPARE(files->currentRow(), -1);
    QVERIFY(!sendQueuedButton->isEnabled());
    QVERIFY(!clearQueuedButton->isEnabled());
}

QTEST_MAIN(SendPanelTest)
#include "SendPanelTest.moc"
