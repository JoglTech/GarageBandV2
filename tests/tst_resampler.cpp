#include "audio/SampleConversion.h"

#include <QTest>

#include <cmath>
#include <numbers>

using namespace gb;

class TestResampler : public QObject
{
    Q_OBJECT

private slots:
    void passThrough()
    {
        const std::vector<float> in{1, 2, 3, 4};
        QCOMPARE(StreamingResampler::resample(in, 48000, 48000), in);
    }

    void lengthMatchesRatio()
    {
        const std::vector<float> in(44100, 0.5f);
        const auto out = StreamingResampler::resample(in, 44100, 48000);
        QCOMPARE(out.size(), size_t(48000));
        // DC stays DC (away from the edges).
        for (size_t i = 10; i < out.size() - 10; ++i)
            QVERIFY(std::abs(out[i] - 0.5f) < 1e-4f);
    }

    void sinePreservedWhenUpsampling()
    {
        const int inRate = 44100;
        const int outRate = 48000;
        std::vector<float> in(inRate / 10);
        for (size_t i = 0; i < in.size(); ++i)
            in[i] = static_cast<float>(std::sin(2 * std::numbers::pi * 440.0 * static_cast<double>(i) / inRate));
        const auto out = StreamingResampler::resample(in, inRate, outRate);
        double maxErr = 0;
        for (size_t i = 8; i + 8 < out.size(); ++i) {
            const double expected = std::sin(2 * std::numbers::pi * 440.0 * static_cast<double>(i) / outRate);
            maxErr = std::max(maxErr, std::abs(expected - out[i]));
        }
        QVERIFY2(maxErr < 0.01, qPrintable(QString::number(maxErr)));
    }

    void chunkedEqualsOneShot()
    {
        std::vector<float> in(5000);
        for (size_t i = 0; i < in.size(); ++i)
            in[i] = static_cast<float>(std::sin(static_cast<double>(i) * 0.01));

        StreamingResampler a(48000, 44100);
        std::vector<float> oneShot;
        a.process(in.data(), in.size(), oneShot);

        StreamingResampler b(48000, 44100);
        std::vector<float> chunked;
        for (size_t pos = 0; pos < in.size(); pos += 77)
            b.process(in.data() + pos, std::min<size_t>(77, in.size() - pos), chunked);

        QCOMPARE(chunked.size(), oneShot.size());
        for (size_t i = 0; i < oneShot.size(); ++i)
            QVERIFY(std::abs(chunked[i] - oneShot[i]) < 1e-6f);
    }

    void interleavedConversion()
    {
        QAudioFormat f;
        f.setSampleRate(48000);
        f.setChannelCount(2);
        f.setSampleFormat(QAudioFormat::Int16);
        const float left[2] = {0.5f, -1.0f};
        const float right[2] = {0.25f, 1.0f};
        QByteArray buffer(f.bytesForFrames(2), 0);
        SampleConversion::writeInterleaved(left, right, 2, f, buffer.data());

        float out[2];
        SampleConversion::extractChannel(buffer.constData(), 2, f, 1, out);
        QVERIFY(std::abs(out[0] - 0.25f) < 1e-3f);
        QVERIFY(std::abs(out[1] - 1.0f) < 1e-3f);

        std::vector<std::vector<float>> planar;
        SampleConversion::appendDeinterleaved(buffer.constData(), 2, f, planar);
        QCOMPARE(planar.size(), size_t(2));
        QVERIFY(std::abs(planar[0][1] + 1.0f) < 1e-3f);
    }
};

QTEST_GUILESS_MAIN(TestResampler)
#include "tst_resampler.moc"
