#include "TestUtils.h"
#include "audio/AudioRenderer.h"
#include "audio/RenderGraphBuilder.h"
#include "model/MasterChannel.h"
#include "model/Project.h"
#include "model/Track.h"
#include "model/TrackFactory.h"

#include <QTest>

using namespace gb;
using namespace gb::test;

namespace {
constexpr int kRate = 48000;

ChannelPreset neutralPreset()
{
    ChannelPreset p;
    p.gateEnabled = false;
    p.compressorEnabled = false;
    p.eqEnabled = false;
    p.ambienceSend = 0.0f;
    p.reverbSend = 0.0f;
    return p;
}

Track *addNeutralTrack(Project &project)
{
    auto track = TrackFactory::createAudioTrack(project);
    track->applyPreset(neutralPreset());
    Track *raw = track.get();
    project.insertTrack(project.tracks()->count(), track.release());
    return raw;
}

struct Rendered
{
    std::vector<float> left, right;
};

Rendered render(AudioRenderer &renderer, int frames)
{
    Rendered r{std::vector<float>(static_cast<size_t>(frames)), std::vector<float>(static_cast<size_t>(frames))};
    renderer.process(r.left.data(), r.right.data(), frames);
    return r;
}

AudioClipPtr scaledRamp(int64_t frames)
{
    std::vector<float> data(static_cast<size_t>(frames));
    for (size_t i = 0; i < data.size(); ++i)
        data[i] = static_cast<float>(i) * 1e-4f;
    return std::make_shared<const AudioClip>(AudioClip::createId(), "r", kRate, std::vector<std::vector<float>>{data});
}
} // namespace

class TestRenderer : public QObject
{
    Q_OBJECT

private slots:
    void regionIsPlacedSampleAccurately()
    {
        Project project(kRate);
        Track *track = addNeutralTrack(project);
        track->setRegions({makeRegion(scaledRamp(5000), 1000, 200, 3000)});

        AudioRenderer renderer(project.master()->parameters());
        renderer.prepare(kRate);
        renderer.setGraph(RenderGraphBuilder::buildLive(project, {}));
        renderer.setPosition(0);
        renderer.setPlaying(true);

        const Rendered out = render(renderer, 5000);
        for (int i = 0; i < 1000; ++i)
            QCOMPARE(out.left[static_cast<size_t>(i)], 0.0f);
        for (int i = 1000; i < 4000; ++i) {
            const float expected = static_cast<float>(200 + (i - 1000)) * 1e-4f;
            QVERIFY2(std::abs(out.left[static_cast<size_t>(i)] - expected) < 1e-5f, qPrintable(QString::number(i)));
            QCOMPARE(out.left[static_cast<size_t>(i)], out.right[static_cast<size_t>(i)]);
        }
        for (int i = 4000; i < 5000; ++i)
            QCOMPARE(out.left[static_cast<size_t>(i)], 0.0f);
        QCOMPARE(renderer.position(), int64_t(5000));
    }

    void regionGainAndFades()
    {
        Project project(kRate);
        AudioRegion r = makeRegion(constantClip(4000, 0.5f), 0);
        r.gain = 0.5f;
        r.fadeIn = 1000;
        r.fadeOut = 1000;
        addNeutralTrack(project)->setRegions({r});

        AudioRenderer renderer(project.master()->parameters());
        renderer.prepare(kRate);
        renderer.setGraph(RenderGraphBuilder::buildLive(project, {}));
        renderer.setPlaying(true);
        const Rendered out = render(renderer, 4000);
        QCOMPARE(out.left[0], 0.0f);                                  // fade-in starts silent
        QVERIFY(std::abs(out.left[500] - 0.125f) < 1e-4f);            // half way: 0.5 * 0.5 * 0.5
        QVERIFY(std::abs(out.left[2000] - 0.25f) < 1e-5f);            // gain only
        QVERIFY(std::abs(out.left[3499] - 0.125f) < 2e-4f);           // fade-out half way
        QCOMPARE(out.left[3999], 0.0f);                               // fade-out ends silent
        for (int i = 1; i < 1000; ++i)
            QVERIFY(out.left[static_cast<size_t>(i)] >= out.left[static_cast<size_t>(i - 1)]);
    }

    void stoppedRendererIsSilentAndKeepsPosition()
    {
        Project project(kRate);
        addNeutralTrack(project)->setRegions({makeRegion(constantClip(10000, 0.5f), 0)});
        AudioRenderer renderer(project.master()->parameters());
        renderer.prepare(kRate);
        renderer.setGraph(RenderGraphBuilder::buildLive(project, {}));
        renderer.setPosition(100);
        const Rendered out = render(renderer, 512);
        for (float v : out.left)
            QCOMPARE(v, 0.0f);
        QCOMPARE(renderer.position(), int64_t(100));
    }

    void muteAndSolo()
    {
        Project project(kRate);
        Track *a = addNeutralTrack(project);
        Track *b = addNeutralTrack(project);
        a->setRegions({makeRegion(constantClip(4096, 0.1f), 0)});
        b->setRegions({makeRegion(constantClip(4096, 0.2f), 0)});

        AudioRenderer renderer(project.master()->parameters());
        renderer.prepare(kRate);
        renderer.setGraph(RenderGraphBuilder::buildLive(project, {}));
        renderer.setPlaying(true);

        auto valueAt = [&](int64_t pos) {
            renderer.setPosition(pos);
            return render(renderer, 256).left[128];
        };

        QVERIFY(std::abs(valueAt(0) - 0.3f) < 1e-5f);
        b->setSolo(true);
        render(renderer, 20000); // let the fader smoothing settle
        QVERIFY(std::abs(valueAt(0) - 0.2f) < 1e-4f);
        b->setSolo(false);
        b->setMuted(true);
        render(renderer, 20000);
        QVERIFY(std::abs(valueAt(0) - 0.1f) < 1e-4f);
    }

    void cycleWrapsAround()
    {
        Project project(kRate);
        addNeutralTrack(project)->setRegions({makeRegion(scaledRamp(2000), 0)});
        AudioRenderer renderer(project.master()->parameters());
        renderer.prepare(kRate);
        renderer.setGraph(RenderGraphBuilder::buildLive(project, {}));
        renderer.setCycle(true, 0, 1000);
        renderer.setPosition(900);
        renderer.setPlaying(true);

        const Rendered out = render(renderer, 300);
        QVERIFY(std::abs(out.left[0] - 900 * 1e-4f) < 1e-5f);
        QVERIFY(std::abs(out.left[99] - 999 * 1e-4f) < 1e-5f);
        QVERIFY(std::abs(out.left[100] - 0.0f) < 1e-5f); // wrapped to the cycle start
        QVERIFY(std::abs(out.left[299] - 199 * 1e-4f) < 1e-5f);
        QCOMPARE(renderer.position(), int64_t(200));

        // While recording the cycle is ignored.
        renderer.setRecording(true);
        renderer.setPosition(900);
        render(renderer, 300);
        QCOMPARE(renderer.position(), int64_t(1200));
    }

    void metronomeClicksOnEveryBeat()
    {
        Project project(kRate);
        AudioRenderer renderer(project.master()->parameters());
        renderer.prepare(kRate);
        renderer.setGraph(RenderGraphBuilder::buildLive(project, {}));
        renderer.setTiming(24000.0, 4); // 120 bpm
        renderer.setMetronomeEnabled(true);
        renderer.setPosition(0);
        renderer.setPlaying(true);

        // Render 2 seconds in odd block sizes and count click onsets.
        std::vector<float> all;
        for (int done = 0; done < 96000;) {
            const int n = std::min(333, 96000 - done);
            const Rendered out = render(renderer, n);
            all.insert(all.end(), out.left.begin(), out.left.end());
            done += n;
        }
        int onsets = 0;
        bool inClick = false;
        int silentRun = 0;
        for (float v : all) {
            if (std::abs(v) > 1e-6f) {
                if (!inClick)
                    ++onsets;
                inClick = true;
                silentRun = 0;
            } else if (++silentRun > 200) {
                inClick = false;
            }
        }
        QCOMPARE(onsets, 4);
    }

    void countInClicksWithoutMetronome()
    {
        Project project(kRate);
        AudioRenderer renderer(project.master()->parameters());
        renderer.prepare(kRate);
        renderer.setGraph(RenderGraphBuilder::buildLive(project, {}));
        renderer.setTiming(24000.0, 4);
        renderer.setMetronomeEnabled(false);
        renderer.setCountInEnd(0);
        renderer.setPosition(-96000); // one bar of count-in
        renderer.setPlaying(true);

        const Rendered countIn = render(renderer, 96000);
        float peak = 0;
        for (float v : countIn.left)
            peak = std::max(peak, std::abs(v));
        QVERIFY(peak > 0.1f);

        const Rendered after = render(renderer, 48000);
        // The first click of bar 1 (at position 0) is no longer part of the count-in.
        for (float v : after.left)
            QCOMPARE(v, 0.0f);
    }

    void inputMonitoring()
    {
        Project project(kRate);
        Track *track = addNeutralTrack(project);
        track->setMonitoring(true);
        AudioRenderer renderer(project.master()->parameters());
        renderer.prepare(kRate);
        renderer.setGraph(RenderGraphBuilder::buildLive(project, track->id()));

        const std::vector<float> input(256, 0.25f);
        renderer.inputBuffer().write(input.data(), input.size());
        const Rendered out = render(renderer, 256);
        QVERIFY(std::abs(out.left[10] - 0.25f) < 1e-5f);
        QVERIFY(std::abs(out.right[255] - 0.25f) < 1e-5f);
        QVERIFY(track->parameters()->peakLeft.load() > 0.2f);

        // Monitoring off: input is metered but not audible.
        track->setMonitoring(false);
        renderer.inputBuffer().write(input.data(), input.size());
        const Rendered silent = render(renderer, 256);
        QCOMPARE(silent.left[10], 0.0f);
    }

    void masterVolumeAndClamp()
    {
        Project project(kRate);
        addNeutralTrack(project)->setRegions({makeRegion(constantClip(4096, 0.9f), 0)});
        addNeutralTrack(project)->setRegions({makeRegion(constantClip(4096, 0.9f), 0)});
        AudioRenderer renderer(project.master()->parameters());
        renderer.prepare(kRate);
        renderer.setGraph(RenderGraphBuilder::buildLive(project, {}));
        renderer.setPlaying(true);
        const Rendered loud = render(renderer, 512);
        QCOMPARE(loud.left[100], 1.0f); // 1.8 clamped
        project.master()->setVolume(0.0);
        render(renderer, 20000); // let the master fader smoothing settle
        renderer.setPosition(0);
        const Rendered quiet = render(renderer, 512);
        QVERIFY(std::abs(quiet.left[511]) < 1e-4f);
    }
};

QTEST_GUILESS_MAIN(TestRenderer)
#include "tst_renderer.moc"
