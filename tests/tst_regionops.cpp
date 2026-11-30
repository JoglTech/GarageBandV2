#include "TestUtils.h"

#include <QTest>

using namespace gb;
using namespace gb::test;

class TestRegionOps : public QObject
{
    Q_OBJECT

private slots:
    void splitInside()
    {
        const AudioRegion r = makeRegion(rampClip(1000), 500, 100, 800);
        const auto parts = RegionOps::split(r, 900);
        QVERIFY(parts.has_value());
        const auto &[left, right] = *parts;
        QCOMPARE(left.id, r.id);
        QVERIFY(right.id != r.id);
        QCOMPARE(left.start, int64_t(500));
        QCOMPARE(left.length, int64_t(400));
        QCOMPARE(left.offset, int64_t(100));
        QCOMPARE(right.start, int64_t(900));
        QCOMPARE(right.offset, int64_t(500));
        QCOMPARE(right.length, int64_t(400));
        QCOMPARE(left.end(), right.start);
        QVERIFY(left.isValid());
        QVERIFY(right.isValid());
    }

    void splitOutsideOrAtEdge()
    {
        const AudioRegion r = makeRegion(rampClip(1000), 0);
        QVERIFY(!RegionOps::split(r, 0).has_value());
        QVERIFY(!RegionOps::split(r, 1000).has_value());
        QVERIFY(!RegionOps::split(r, 10).has_value()); // shorter than the minimum length
        QVERIFY(!RegionOps::split(r, 5000).has_value());
    }

    void trimStartKeepsAudioAnchored()
    {
        const AudioRegion r = makeRegion(rampClip(1000), 1000, 200, 500);
        const AudioRegion t = RegionOps::trimStart(r, 1100);
        QCOMPARE(t.start, int64_t(1100));
        QCOMPARE(t.offset, int64_t(300));
        QCOMPARE(t.length, int64_t(400));
        QCOMPARE(t.end(), r.end());
        // Extending to the left is limited by the start of the clip.
        const AudioRegion e = RegionOps::trimStart(r, 0);
        QCOMPARE(e.offset, int64_t(0));
        QCOMPARE(e.start, int64_t(800));
        QCOMPARE(e.end(), r.end());
    }

    void trimStartNeverBelowZero()
    {
        const AudioRegion r = makeRegion(rampClip(1000), 100, 500, 400);
        const AudioRegion e = RegionOps::trimStart(r, -1000);
        QCOMPARE(e.start, int64_t(0));
        QCOMPARE(e.offset, int64_t(400));
        QVERIFY(e.isValid());
    }

    void trimEndLimits()
    {
        const AudioRegion r = makeRegion(rampClip(1000), 0, 200, 500);
        QCOMPARE(RegionOps::trimEnd(r, 300).length, int64_t(300));
        QCOMPARE(RegionOps::trimEnd(r, 100000).length, int64_t(800)); // clip end
        QCOMPARE(RegionOps::trimEnd(r, 1).length, RegionOps::kMinimumLength);
    }

    void overwriteSplitsUnderlyingRegion()
    {
        RegionList list{makeRegion(rampClip(10000), 0)};
        const QString originalId = list.front().id;
        const AudioRegion top = makeRegion(rampClip(1000), 4000);
        RegionOps::placeWithOverwrite(list, top);

        QCOMPARE(list.size(), size_t(3));
        QCOMPARE(list[0].id, originalId);
        QCOMPARE(list[0].start, int64_t(0));
        QCOMPARE(list[0].end(), int64_t(4000));
        QCOMPARE(list[1].id, top.id);
        QCOMPARE(list[2].start, int64_t(5000));
        QCOMPARE(list[2].offset, int64_t(5000));
        QCOMPARE(list[2].end(), int64_t(10000));
        QVERIFY(list[2].id != originalId);
    }

    void overwriteRemovesCoveredAndTrimsPartial()
    {
        RegionList list{makeRegion(rampClip(1000), 0), makeRegion(rampClip(1000), 1000),
                        makeRegion(rampClip(1000), 2000)};
        const AudioRegion top = makeRegion(rampClip(1600), 500); // covers 500..2100
        RegionOps::placeWithOverwrite(list, top);

        QCOMPARE(list.size(), size_t(3));
        QCOMPARE(list[0].end(), int64_t(500));
        QCOMPARE(list[1].id, top.id);
        QCOMPARE(list[2].start, int64_t(2100));
        QCOMPARE(list[2].offset, int64_t(100));
        QCOMPARE(list[2].length, int64_t(900));
    }

    void overwriteReplacesSameId()
    {
        AudioRegion r = makeRegion(rampClip(1000), 0);
        RegionList list{r};
        r.start = 5000;
        RegionOps::placeWithOverwrite(list, r);
        QCOMPARE(list.size(), size_t(1));
        QCOMPARE(list[0].start, int64_t(5000));
    }

    void removeAndIndex()
    {
        RegionList list{makeRegion(rampClip(100), 0), makeRegion(rampClip(100), 200)};
        const QString id = list[1].id;
        QCOMPARE(RegionOps::indexOf(list, id), 1);
        QVERIFY(RegionOps::remove(list, id));
        QVERIFY(!RegionOps::remove(list, id));
        QCOMPARE(RegionOps::indexOf(list, id), -1);
    }

    void fadesSurviveEditsConsistently()
    {
        AudioRegion r = makeRegion(rampClip(10000), 0);
        r.fadeIn = 1000;
        r.fadeOut = 2000;
        QVERIFY(r.isValid());

        const auto parts = RegionOps::split(r, 5000);
        QVERIFY(parts.has_value());
        QCOMPARE(parts->first.fadeIn, int64_t(1000));
        QCOMPARE(parts->first.fadeOut, int64_t(0)); // the cut gets no fade
        QCOMPARE(parts->second.fadeIn, int64_t(0));
        QCOMPARE(parts->second.fadeOut, int64_t(2000));

        // Trimming into a fade shortens it.
        const AudioRegion t = RegionOps::trimEnd(r, 1500);
        QVERIFY(t.isValid());
        QVERIFY(t.fadeIn + t.fadeOut <= t.length);

        // Fade setters clamp to what is left.
        QCOMPARE(RegionOps::withFadeIn(r, 50000).fadeIn, int64_t(8000));
        QCOMPARE(RegionOps::withFadeOut(r, -5).fadeOut, int64_t(0));

        // Overwrite: the visible remainders lose the fade at their cut edge.
        RegionList list{r};
        RegionOps::placeWithOverwrite(list, makeRegion(rampClip(1000), 4000));
        QCOMPARE(list.size(), size_t(3));
        QCOMPARE(list[0].fadeIn, int64_t(1000));
        QCOMPARE(list[0].fadeOut, int64_t(0));
        QCOMPARE(list[2].fadeIn, int64_t(0));
        QCOMPARE(list[2].fadeOut, int64_t(2000));
    }

    void fadeEnvelopeShape()
    {
        QCOMPARE(fadeEnvelope(0, 1000, 100, 0), 0.0f);
        QCOMPARE(fadeEnvelope(100, 1000, 100, 0), 1.0f);
        QVERIFY(std::abs(fadeEnvelope(50, 1000, 100, 0) - 0.5f) < 1e-6f);
        QCOMPARE(fadeEnvelope(999, 1000, 0, 100), 0.0f);
        QCOMPARE(fadeEnvelope(500, 1000, 100, 100), 1.0f);
        QCOMPARE(fadeEnvelope(10, 1000, 0, 0), 1.0f);
    }

    void peakCache()
    {
        auto clip = rampClip(100000);
        const auto p = clip->peakInRange(1000, 1010);
        QCOMPARE(p.min, 1000.0f);
        QCOMPARE(p.max, 1009.0f);
        const auto big = clip->peakInRange(0, 100000);
        QCOMPARE(big.min, 0.0f);
        QCOMPARE(big.max, 99999.0f);
        const auto empty = clip->peakInRange(200000, 300000);
        QCOMPARE(empty.max, 0.0f);
    }
};

QTEST_GUILESS_MAIN(TestRegionOps)
#include "tst_regionops.moc"
