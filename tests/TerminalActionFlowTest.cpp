#include "TerminalActionFlow.h"

#include <QtTest>

class TerminalActionFlowTest : public QObject
{
    Q_OBJECT

private slots:
    void blocksEmptyCopyActions();
    void allowsNonEmptyCopyActions();
    void checksExportAvailability();
    void returnsExportFailureFeedback();
    void returnsPauseDisplayFeedback();
    void returnsInspectorFeedback();
    void returnsTerminalActionMessages();
};

void TerminalActionFlowTest::blocksEmptyCopyActions()
{
    struct Case {
        TerminalCopyAction action;
        QString message;
    };
    const Case cases[] = {
        {TerminalCopyAction::Selection, QStringLiteral("No terminal selection to copy")},
        {TerminalCopyAction::Text, QStringLiteral("No terminal text to copy")},
        {TerminalCopyAction::RxHex, QStringLiteral("No RX hex to copy")},
        {TerminalCopyAction::TxHex, QStringLiteral("No TX hex to copy")},
        {TerminalCopyAction::AllHex, QStringLiteral("No hex data to copy")},
    };

    for (const Case &entry : cases) {
        const TerminalCopyFeedback feedback = TerminalActionFlow::copyFeedback(entry.action, QString());
        QVERIFY(!feedback.copy);
        QCOMPARE(feedback.statusMessage, entry.message);
    }
}

void TerminalActionFlowTest::allowsNonEmptyCopyActions()
{
    struct Case {
        TerminalCopyAction action;
        QString message;
    };
    const Case cases[] = {
        {TerminalCopyAction::Selection, QStringLiteral("Selection copied")},
        {TerminalCopyAction::Text, QStringLiteral("Terminal text copied")},
        {TerminalCopyAction::RxHex, QStringLiteral("RX hex copied")},
        {TerminalCopyAction::TxHex, QStringLiteral("TX hex copied")},
        {TerminalCopyAction::AllHex, QStringLiteral("All hex copied")},
    };

    for (const Case &entry : cases) {
        const TerminalCopyFeedback feedback = TerminalActionFlow::copyFeedback(entry.action, QStringLiteral("payload"));
        QVERIFY(feedback.copy);
        QCOMPARE(feedback.statusMessage, entry.message);
    }
}

void TerminalActionFlowTest::checksExportAvailability()
{
    TerminalExportCheck check = TerminalActionFlow::exportCheck(0);
    QVERIFY(!check.allowed);
    QCOMPARE(check.statusMessage, QStringLiteral("No terminal text to export"));

    check = TerminalActionFlow::exportCheck(3);
    QVERIFY(check.allowed);
    QVERIFY(check.statusMessage.isEmpty());
}

void TerminalActionFlowTest::returnsExportFailureFeedback()
{
    const TerminalExportFailure failure = TerminalActionFlow::exportFailure(QStringLiteral("/tmp/out.txt"),
                                                                            QStringLiteral("Permission denied"));

    QCOMPARE(failure.dialogTitle, QStringLiteral("NekoCom"));
    QCOMPARE(failure.dialogMessage, QStringLiteral("Failed to write file:\n/tmp/out.txt\nPermission denied"));
    QCOMPARE(failure.errorLogMessage, QStringLiteral("Export failed: Permission denied"));
}

void TerminalActionFlowTest::returnsPauseDisplayFeedback()
{
    TerminalPauseFeedback feedback = TerminalActionFlow::pauseFeedback(true);
    QVERIFY(feedback.stopRenderTimer);
    QVERIFY(!feedback.renderTerminal);
    QVERIFY(!feedback.renderInspector);
    QVERIFY(feedback.updateStatus);
    QCOMPARE(feedback.statusMessage, QStringLiteral("Display paused"));

    feedback = TerminalActionFlow::pauseFeedback(false);
    QVERIFY(!feedback.stopRenderTimer);
    QVERIFY(feedback.renderTerminal);
    QVERIFY(feedback.renderInspector);
    QVERIFY(feedback.updateStatus);
    QCOMPARE(feedback.statusMessage, QStringLiteral("Display resumed"));
}

void TerminalActionFlowTest::returnsInspectorFeedback()
{
    TerminalInspectorFeedback feedback = TerminalActionFlow::inspectorVisibilityFeedback(true, false);
    QVERIFY(feedback.renderInspector);
    QCOMPARE(feedback.statusMessage, QStringLiteral("Inspector shown"));

    feedback = TerminalActionFlow::inspectorVisibilityFeedback(true, true);
    QVERIFY(!feedback.renderInspector);
    QCOMPARE(feedback.statusMessage, QStringLiteral("Inspector shown"));

    feedback = TerminalActionFlow::inspectorVisibilityFeedback(false, false);
    QVERIFY(!feedback.renderInspector);
    QCOMPARE(feedback.statusMessage, QStringLiteral("Inspector hidden"));

    QVERIFY(TerminalActionFlow::shouldRenderInspector(true, false));
    QVERIFY(!TerminalActionFlow::shouldRenderInspector(true, true));
    QVERIFY(!TerminalActionFlow::shouldRenderInspector(false, false));
}

void TerminalActionFlowTest::returnsTerminalActionMessages()
{
    QCOMPARE(TerminalActionFlow::exportSuccessMessage(), QStringLiteral("Terminal exported"));
    QCOMPARE(TerminalActionFlow::clearMessage(), QStringLiteral("Terminal cleared"));
    QCOMPARE(TerminalActionFlow::filtersResetMessage(), QStringLiteral("Filters reset"));
}

QTEST_MAIN(TerminalActionFlowTest)
#include "TerminalActionFlowTest.moc"
