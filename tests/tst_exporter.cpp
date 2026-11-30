#include "TestUtils.h"
#include "io/MixdownExporter.h"
#include "io/WavFile.h"
#include "io/export/ExportFormats.h"
#include "io/export/PcmEncoders.h"
#include "model/Project.h"
#include "model/Track.h"
#include "model/TrackFactory.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#ifdef GB_HAVE_FFMPEG
extern "C" {
#include <libavformat/avformat.h>
}
#endif

using namespace gb;
using namespace gb::test;

namespace {

void addSineTrack(Project &project, int64_t start, int64_t frames)
{
    auto track = TrackFactory::createAudioTrack(project);
    track->setRegions({makeRegion(sineClip(frames, 220, 0.5f, project.sampleRate()), start)});
    project.insertTrack(project.tracks()->count(), track.release());
}

bool runExport(const Project &project, const QString &path, const QString &format, int quality, QString *message)
{
    MixdownExporter exporter;
    QSignalSpy finished(&exporter, &MixdownExporter::finished);
    if (!exporter.start(project, path, format, quality, message))
        return false;
    if (!finished.wait(60000)) {
        *message = "timeout";
        return false;
    }
    *message = finished.at(0).at(1).toString();
    return finished.at(0).at(0).toBool();
}

#ifdef GB_HAVE_FFMPEG
/// Decoded duration in seconds and sample rate as reported by libavformat.
std::pair<double, int> probe(const QString &path)
{
    AVFormatContext *ctx = nullptr;
    if (avformat_open_input(&ctx, path.toUtf8().constData(), nullptr, nullptr) < 0)
        return {-1.0, 0};
    avformat_find_stream_info(ctx, nullptr);
    double seconds = ctx->duration > 0 ? static_cast<double>(ctx->duration) / AV_TIME_BASE : -1.0;
    int rate = ctx->nb_streams > 0 ? ctx->streams[0]->codecpar->sample_rate : 0;
    avformat_close_input(&ctx);
    return {seconds, rate};
}
#endif

} // namespace

class TestExporter : public QObject
{
    Q_OBJECT

private slots:
    void registryIsConsistent()
    {
        const auto &formats = ExportFormats::all();
        QVERIFY(formats.size() >= 2);
        for (const ExportFormat &f : formats) {
            QVERIFY(!f.id.isEmpty());
            QVERIFY(!f.extension.isEmpty());
            QVERIFY(!f.qualities.isEmpty());
            QVERIFY(f.defaultQuality >= 0 && f.defaultQuality < f.qualities.size());
            QCOMPARE(ExportFormats::createEncoder(f.id, 0) != nullptr, f.available);
        }
        QVERIFY(ExportFormats::find("wav")->available);
        QVERIFY(ExportFormats::find("aiff")->available);
        QVERIFY(ExportFormats::find("nope") == nullptr);
        QVERIFY(ExportFormats::createEncoder("nope", 0) == nullptr);
    }

    void aiffSampleRateEncoding()
    {
        // 44100 Hz as 80-bit extended float: 40 0E AC 44 00 00 00 00 00 00
        QCOMPARE(AiffEncoder::toExtended80(44100).toHex(), QByteArray("400eac44000000000000"));
        QCOMPARE(AiffEncoder::toExtended80(48000).toHex(), QByteArray("400ebb80000000000000"));
    }

    void wavExportWithTail()
    {
        Project project(48000);
        addSineTrack(project, 24000, 48000);

        QTemporaryDir dir;
        const QString path = dir.filePath("mix.wav");
        QString message;
        QVERIFY2(runExport(project, path, "wav", 1, &message), qPrintable(message));

        const auto wav = WavFile::read(path, &message);
        QVERIFY2(wav.has_value(), qPrintable(message));
        QCOMPARE(wav->channels.size(), size_t(2));
        const auto expected = static_cast<size_t>(72000 + MixdownExporter::kTailSeconds * 48000);
        QCOMPARE(wav->channels[0].size(), expected);

        float before = 0, during = 0;
        for (size_t i = 0; i < 24000; ++i)
            before = std::max(before, std::abs(wav->channels[0][i]));
        for (size_t i = 30000; i < 60000; ++i)
            during = std::max(during, std::abs(wav->channels[0][i]));
        QVERIFY(before < 1e-4f);
        QVERIFY(during > 0.2f);
    }

    void everyAvailableFormat_data()
    {
        QTest::addColumn<QString>("format");
        QTest::addColumn<int>("quality");
        for (const ExportFormat &f : ExportFormats::all()) {
            if (!f.available) {
                qInfo("Format %s is not available in this build", qPrintable(f.id));
                continue;
            }
            for (int q = 0; q < f.qualities.size(); ++q)
                QTest::newRow(qPrintable(f.id + "/" + f.qualities[q])) << f.id << q;
        }
    }

    void everyAvailableFormat()
    {
        QFETCH(QString, format);
        QFETCH(int, quality);

        Project project(44100);
        addSineTrack(project, 0, 44100); // 1 s of audio + 2 s tail = 3 s

        QTemporaryDir dir;
        const ExportFormat *info = ExportFormats::find(format);
        const QString path = dir.filePath("song." + info->extension);
        QString message;
        QVERIFY2(runExport(project, path, format, quality, &message), qPrintable(message));

        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray head = file.read(12);
        QVERIFY2(file.size() > 1000, qPrintable(QString::number(file.size())));

        if (format == "wav")
            QVERIFY(head.startsWith("RIFF") && head.mid(8, 4) == "WAVE");
        else if (format == "aiff")
            QVERIFY(head.startsWith("FORM") && head.mid(8, 4) == "AIFF");
        else if (format == "flac")
            QVERIFY(head.startsWith("fLaC"));
        else if (format == "mp3")
            QVERIFY(head.startsWith("ID3") || (static_cast<uchar>(head[0]) == 0xFF && (static_cast<uchar>(head[1]) & 0xE0) == 0xE0));
        else if (format == "aac" || format == "alac")
            QCOMPARE(head.mid(4, 4), QByteArray("ftyp"));
        else if (format == "ogg" || format == "opus")
            QVERIFY(head.startsWith("OggS"));

        if (format == "aiff" || format == "wav") {
            // The built-in formats are read back by size: 3 s of stereo audio.
            const int bytesPerSample = format == "wav" ? (quality == 0 ? 2 : quality == 1 ? 3 : 4) : (quality == 0 ? 2 : 3);
            QVERIFY(file.size() >= 3 * 44100 * 2 * bytesPerSample);
        }

#ifdef GB_HAVE_FFMPEG
        const auto [seconds, rate] = probe(path);
        QVERIFY2(std::abs(seconds - 3.0) < 0.15, qPrintable(QString::number(seconds)));
        QVERIFY(rate == 44100 || (format == "opus" && rate == 48000));
#endif
    }

    void cycleRangeIsExported()
    {
        Project project(48000);
        addSineTrack(project, 0, 480000);
        project.setCycleRange(48000, 96000);
        project.setCycleEnabled(true);

        QTemporaryDir dir;
        QString message;
        QVERIFY2(runExport(project, dir.filePath("cycle.wav"), "wav", 1, &message), qPrintable(message));
        const auto wav = WavFile::read(dir.filePath("cycle.wav"));
        QVERIFY(wav.has_value());
        QCOMPARE(wav->channels[0].size(), size_t(48000 + MixdownExporter::kTailSeconds * 48000));
    }

    void rejectsEmptySongAndUnknownFormat()
    {
        Project project(48000);
        MixdownExporter exporter;
        QTemporaryDir dir;
        QString error;
        QVERIFY(!exporter.start(project, dir.filePath("x.wav"), "wav", 0, &error));
        QVERIFY(!error.isEmpty());

        addSineTrack(project, 0, 1000);
        error.clear();
        QVERIFY(!exporter.start(project, dir.filePath("x.xyz"), "xyz", 0, &error));
        QVERIFY(!error.isEmpty());
    }

    void cancelRemovesPartialFile()
    {
        Project project(48000);
        addSineTrack(project, 0, 48000 * 600); // 10 minutes
        QTemporaryDir dir;
        const QString path = dir.filePath("long.aiff");
        MixdownExporter exporter;
        QSignalSpy finished(&exporter, &MixdownExporter::finished);
        QVERIFY(exporter.start(project, path, "aiff", 1, nullptr));
        exporter.cancel();
        QVERIFY(finished.wait(60000));
        QVERIFY(!finished.at(0).at(0).toBool());
        QVERIFY(!QFile::exists(path));
    }
};

QTEST_GUILESS_MAIN(TestExporter)
#include "tst_exporter.moc"
