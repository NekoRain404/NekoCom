#include "LineStateFlow.h"

#include <QtTest>

class LineStateFlowTest : public QObject
{
    Q_OBJECT

private slots:
    void formatsDtrFeedback();
    void formatsRtsFeedback();
};

void LineStateFlowTest::formatsDtrFeedback()
{
    const LineStateFeedback enabled = LineStateFlow::feedback(SerialLine::Dtr,
                                                              true,
                                                              QStringLiteral("Permission denied"));
    QCOMPARE(enabled.statusMessage, QStringLiteral("DTR preset saved"));
    QCOMPARE(enabled.successLogMessage, QStringLiteral("DTR on"));
    QCOMPARE(enabled.failureLogMessage, QStringLiteral("DTR update failed: Permission denied"));

    const LineStateFeedback disabled = LineStateFlow::feedback(SerialLine::Dtr, false);
    QCOMPARE(disabled.successLogMessage, QStringLiteral("DTR off"));
}

void LineStateFlowTest::formatsRtsFeedback()
{
    const LineStateFeedback enabled = LineStateFlow::feedback(SerialLine::Rts,
                                                              true,
                                                              QStringLiteral("Device offline"));
    QCOMPARE(enabled.statusMessage, QStringLiteral("RTS preset saved"));
    QCOMPARE(enabled.successLogMessage, QStringLiteral("RTS on"));
    QCOMPARE(enabled.failureLogMessage, QStringLiteral("RTS update failed: Device offline"));

    const LineStateFeedback disabled = LineStateFlow::feedback(SerialLine::Rts, false);
    QCOMPARE(disabled.successLogMessage, QStringLiteral("RTS off"));
}

QTEST_MAIN(LineStateFlowTest)
#include "LineStateFlowTest.moc"
