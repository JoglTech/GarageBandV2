#include "model/TimeGrid.h"

#include <QTest>

using namespace gb;

class TestTimeGrid : public QObject
{
    Q_OBJECT

private slots:
    void samplesPerBeat()
    {
        const TimeGrid g(48000, 120, 4, 4);
        QCOMPARE(g.samplesPerBeat(), 24000.0);
        QCOMPARE(g.samplesPerBar(), 96000.0);
        QCOMPARE(g.sampleAtBar(1), int64_t(0));
        QCOMPARE(g.sampleAtBar(3), int64_t(192000));
    }

    void positionAt()
    {
        const TimeGrid g(48000, 120, 4, 4);
        auto p = g.positionAt(0);
        QCOMPARE(p.bar, 1);
        QCOMPARE(p.beat, 1);
        p = g.positionAt(24000 * 5); // beat 6 -> bar 2, beat 2
        QCOMPARE(p.bar, 2);
        QCOMPARE(p.beat, 2);
        p = g.positionAt(24000 * 4 - 1); // just before bar 2
        QCOMPARE(p.bar, 1);
        QCOMPARE(p.beat, 4);
        QCOMPARE(p.division, 4);
    }

    void negativePositionsDuringCountIn()
    {
        const TimeGrid g(48000, 120, 4, 4);
        auto p = g.positionAt(-24000 * 4); // one bar before the start
        QCOMPARE(p.bar, 0);
        QCOMPARE(p.beat, 1);
        p = g.positionAt(-1);
        QCOMPARE(p.bar, 0);
        QCOMPARE(p.beat, 4);
    }

    void threeFour()
    {
        const TimeGrid g(44100, 90, 3, 4);
        const auto p = g.positionAt(g.sampleAtBeat(4)); // 5th beat -> bar 2 beat 2
        QCOMPARE(p.bar, 2);
        QCOMPARE(p.beat, 2);
    }

    void snap()
    {
        const TimeGrid g(48000, 120, 4, 4);
        QCOMPARE(g.snap(11999, 1.0), int64_t(0));
        QCOMPARE(g.snap(12001, 1.0), int64_t(24000));
        QCOMPARE(g.snap(100000, 4.0), int64_t(96000));
        QCOMPARE(g.snap(5, 0.0), int64_t(5));
    }

    void clock()
    {
        QCOMPARE(TimeGrid::formatClock(0, 48000), QStringLiteral("00:00.0"));
        QCOMPARE(TimeGrid::formatClock(48000 * 75 + 24000, 48000), QStringLiteral("01:15.5"));
        QCOMPARE(TimeGrid::formatClock(-48000, 48000), QStringLiteral("-00:01.0"));
    }
};

QTEST_GUILESS_MAIN(TestTimeGrid)
#include "tst_timegrid.moc"
