#include "audio/Metronome.h"
#include "dsp/Biquad.h"
#include "dsp/ChannelProcessor.h"
#include "dsp/DspMath.h"
#include "dsp/Dynamics.h"
#include "dsp/Reverb.h"

#include <QTest>

#include <cmath>
#include <numbers>
#include <vector>

using namespace gb;
using namespace gb::dsp;

namespace {
constexpr double kRate = 48000.0;

double rmsOfFilteredSine(const BiquadCoefficients &c, double hz)
{
    Biquad f;
    f.setCoefficients(c);
    double sum = 0;
    int count = 0;
    for (int i = 0; i < 48000; ++i) {
        const auto x = static_cast<float>(std::sin(2 * std::numbers::pi * hz * i / kRate));
        const float y = f.process(x);
        if (i > 24000) {
            sum += y * y;
            ++count;
        }
    }
    return std::sqrt(sum / count) * std::sqrt(2.0); // amplitude
}
} // namespace

class TestDsp : public QObject
{
    Q_OBJECT

private slots:
    void faderLaw()
    {
        QCOMPARE(Fader::positionToGain(0.0f), 0.0f);
        QVERIFY(std::abs(Fader::positionToGain(Fader::unityPosition()) - 1.0f) < 1e-6f);
        QVERIFY(std::abs(gainToDb(Fader::positionToGain(1.0f)) - 6.0206f) < 1e-3f);
        QVERIFY(std::abs(dbToGain(-6.0206f) - 0.5f) < 1e-4f);
    }

    void biquadMatchesAnalyticResponse()
    {
        const auto peak = BiquadCoefficients::peaking(kRate, 1000, 0.9, 9.0);
        QVERIFY(std::abs(peak.magnitudeDb(1000, kRate) - 9.0) < 0.05);
        QVERIFY(std::abs(20 * std::log10(rmsOfFilteredSine(peak, 1000)) - 9.0) < 0.1);

        const auto hp = BiquadCoefficients::highPass(kRate, 200, 0.707);
        QVERIFY(hp.magnitudeDb(20, kRate) < -35.0);
        QVERIFY(std::abs(hp.magnitudeDb(5000, kRate)) < 0.1);
        QVERIFY(std::abs(hp.magnitudeDb(200, kRate) + 3.0) < 0.1);

        const auto low = BiquadCoefficients::lowShelf(kRate, 100, 6.0);
        QVERIFY(std::abs(low.magnitudeDb(20, kRate) - 6.0) < 0.3);
        QVERIFY(std::abs(low.magnitudeDb(5000, kRate)) < 0.1);

        const auto high = BiquadCoefficients::highShelf(kRate, 8000, -6.0);
        QVERIFY(std::abs(high.magnitudeDb(20000, kRate) + 6.0) < 0.5);
        QVERIFY(std::abs(high.magnitudeDb(100, kRate)) < 0.1);
    }

    void flatEqIsTransparent()
    {
        ChannelPreset p;
        p.lowCutFrequency = ChannelPreset::kLowCutOffHz;
        for (double hz : {30.0, 500.0, 3000.0, 15000.0})
            QVERIFY(std::abs(ChannelProcessor::eqResponseDb(p, hz, kRate)) < 1e-6);
    }

    void compressorReducesLoudSignals()
    {
        Compressor c;
        c.prepare(kRate);
        c.setAmount(1.0f);
        std::vector<float> l(48000, 0.9f), r(48000, 0.9f);
        c.process(l.data(), r.data(), 48000);
        QVERIFY(c.gainReductionDb() > 10.0f);
        QVERIFY(l.back() < 0.9f);

        Compressor off;
        off.prepare(kRate);
        off.setAmount(0.0f);
        std::vector<float> a(1000, 0.5f), b(1000, 0.5f);
        off.process(a.data(), b.data(), 1000);
        QVERIFY(std::abs(a.back() - 0.5f) < 1e-6f);
    }

    void gateClosesOnSilenceAndOpensOnSignal()
    {
        NoiseGate g;
        g.prepare(kRate);
        g.setThresholdDb(-40.0f);
        std::vector<float> quietL(48000, 0.001f), quietR(48000, 0.001f);
        g.process(quietL.data(), quietR.data(), 48000);
        QVERIFY(std::abs(quietL.back()) < 1e-5f);
        std::vector<float> loudL(4800, 0.5f), loudR(4800, 0.5f);
        g.process(loudL.data(), loudR.data(), 4800);
        QVERIFY(std::abs(loudL.back() - 0.5f) < 1e-3f);
    }

    void reverbProducesDecayingTail()
    {
        Reverb rv;
        rv.prepare(kRate, {0.8f, 0.4f, 1.0f});
        std::vector<float> in(96000, 0.0f);
        in[0] = 1.0f;
        std::vector<float> outL(96000, 0.0f), outR(96000, 0.0f);
        rv.processAdding(in.data(), in.data(), outL.data(), outR.data(), 96000, 1.0f);
        double early = 0, late = 0;
        for (int i = 0; i < 24000; ++i)
            early += std::abs(outL[static_cast<size_t>(i)]);
        for (int i = 72000; i < 96000; ++i)
            late += std::abs(outL[static_cast<size_t>(i)]);
        QVERIFY(early > 0.01);
        QVERIFY(late < early);
        for (float v : outL)
            QVERIFY(std::isfinite(v));
    }

    void metronomeAccentsDownbeat()
    {
        Metronome m;
        m.prepare(kRate);
        std::vector<float> l(96000, 0.0f), r(96000, 0.0f);
        m.render(l.data(), r.data(), 96000, 0, 24000.0, 4, 1.0f);
        auto peakAround = [&](int start) {
            float p = 0;
            for (int i = start; i < start + 1000; ++i)
                p = std::max(p, std::abs(l[static_cast<size_t>(i)]));
            return p;
        };
        QVERIFY(peakAround(0) > peakAround(24000)); // accent on beat 1
        QVERIFY(peakAround(24000) > 0.1f);
        QCOMPARE(l[23999], 0.0f);
    }
};

QTEST_GUILESS_MAIN(TestDsp)
#include "tst_dsp.moc"
