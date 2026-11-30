#include "io/WavFile.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <QtEndian>

#include <cmath>

using namespace gb;

class TestWavFile : public QObject
{
    Q_OBJECT

private:
    static std::vector<std::vector<float>> testSignal()
    {
        std::vector<std::vector<float>> ch(2, std::vector<float>(1001));
        for (size_t i = 0; i < ch[0].size(); ++i) {
            ch[0][i] = std::sin(static_cast<float>(i) * 0.05f) * 0.8f;
            ch[1][i] = -ch[0][i] * 0.5f;
        }
        return ch;
    }

private slots:
    void floatRoundTripIsLossless()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("f.wav");
        const auto in = testSignal();
        QString error;
        QVERIFY2(WavFile::write(path, 44100, in, WavFile::SampleFormat::Float32, &error), qPrintable(error));
        const auto out = WavFile::read(path, &error);
        QVERIFY2(out.has_value(), qPrintable(error));
        QCOMPARE(out->sampleRate, 44100);
        QCOMPARE(out->channels.size(), size_t(2));
        QCOMPARE(out->channels[0].size(), in[0].size());
        for (size_t c = 0; c < 2; ++c)
            for (size_t i = 0; i < in[c].size(); ++i)
                QCOMPARE(out->channels[c][i], in[c][i]);
    }

    void pcmRoundTripsWithinQuantisation()
    {
        QTemporaryDir dir;
        const auto in = testSignal();
        for (auto [format, tolerance] : {std::pair{WavFile::SampleFormat::Pcm16, 1.0f / 16000.0f},
                                         std::pair{WavFile::SampleFormat::Pcm24, 1.0f / 4000000.0f}}) {
            const QString path = dir.filePath("p.wav");
            QVERIFY(WavFile::write(path, 48000, in, format));
            const auto out = WavFile::read(path);
            QVERIFY(out.has_value());
            QCOMPARE(out->channels[1].size(), in[1].size());
            for (size_t i = 0; i < in[1].size(); ++i)
                QVERIFY(std::abs(out->channels[1][i] - in[1][i]) <= tolerance);
        }
    }

    void clipsOutOfRangeForPcm()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("clip.wav");
        QVERIFY(WavFile::write(path, 48000, {{2.0f, -2.0f}}, WavFile::SampleFormat::Pcm16));
        const auto out = WavFile::read(path);
        QVERIFY(out.has_value());
        QVERIFY(out->channels[0][0] <= 1.0f && out->channels[0][0] > 0.99f);
        QVERIFY(out->channels[0][1] >= -1.0f && out->channels[0][1] < -0.99f);
    }

    void readsHandWritten8BitWithExtraChunk()
    {
        // RIFF header, a "LIST" chunk with odd size (padding byte) before "fmt ".
        QByteArray b;
        auto put32 = [&b](quint32 v) { char x[4]; qToLittleEndian(v, x); b.append(x, 4); };
        auto put16 = [&b](quint16 v) { char x[2]; qToLittleEndian(v, x); b.append(x, 2); };
        b.append("RIFF", 4);
        put32(0); // size (ignored by the reader)
        b.append("WAVE", 4);
        b.append("LIST", 4);
        put32(3);
        b.append("abc", 3);
        b.append('\0'); // pad
        b.append("fmt ", 4);
        put32(16);
        put16(1);    // PCM
        put16(1);    // mono
        put32(8000); // rate
        put32(8000);
        put16(1);
        put16(8);
        b.append("data", 4);
        put32(3);
        b.append(char(128));
        b.append(char(255));
        b.append(char(0));

        QTemporaryDir dir;
        QFile f(dir.filePath("u8.wav"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(b);
        f.close();

        const auto out = WavFile::read(f.fileName());
        QVERIFY(out.has_value());
        QCOMPARE(out->sampleRate, 8000);
        QCOMPARE(out->channels[0].size(), size_t(3));
        QCOMPARE(out->channels[0][0], 0.0f);
        QVERIFY(out->channels[0][1] > 0.99f);
        QCOMPARE(out->channels[0][2], -1.0f);
    }

    void rejectsGarbage()
    {
        QTemporaryDir dir;
        QFile f(dir.filePath("x.wav"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("not a wave file at all");
        f.close();
        QString error;
        QVERIFY(!WavFile::read(f.fileName(), &error).has_value());
        QVERIFY(!error.isEmpty());
        QVERIFY(!WavFile::read(dir.filePath("missing.wav")).has_value());
    }
};

QTEST_GUILESS_MAIN(TestWavFile)
#include "tst_wavfile.moc"
