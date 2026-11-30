#include "TestUtils.h"
#include "io/ProjectSerializer.h"
#include "model/MasterChannel.h"
#include "model/Project.h"
#include "model/Track.h"
#include "model/TrackFactory.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace gb;
using namespace gb::test;

class TestSerializer : public QObject
{
    Q_OBJECT

private:
    static void populate(Project &p)
    {
        p.setTempo(97.5);
        p.setTimeSignature(3, 4);
        p.setKeyName("Amin");
        p.setMetronomeEnabled(true);
        p.setCycleRange(48000, 96000);
        p.setCycleEnabled(true);
        p.master()->setVolume(0.5);
        p.master()->setReverbReturn(0.3);

        auto a = TrackFactory::createAudioTrack(p);
        a->setName("Vocals");
        a->setMuted(true);
        a->setPan(-0.5);
        a->setEqMidDb(4.5);
        a->setLowCutFrequency(120);
        const auto clip = sineClip(30000, 440, 0.5f, p.sampleRate());
        AudioRegion faded = makeRegion(clip, 1000, 500, 20000);
        faded.gain = 0.5f;
        faded.fadeIn = 2400;
        faded.fadeOut = 4800;
        a->setRegions({faded, makeRegion(clip, 50000)}); // shared clip
        p.insertTrack(0, a.release());

        auto b = TrackFactory::createAudioTrack(p);
        b->setSolo(true);
        p.insertTrack(1, b.release());
    }

private slots:
    void roundTrip()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("Song.gbproj");

        Project original(48000);
        populate(original);
        QString error;
        QVERIFY2(ProjectSerializer::save(original, path, &error), qPrintable(error));
        QVERIFY(!original.isModified());
        QCOMPARE(original.filePath(), QFileInfo(path).absoluteFilePath());

        // Shared clip -> exactly one media file.
        QDir media(dir.filePath("Song Media"));
        QCOMPARE(media.entryList({"*.wav"}, QDir::Files).size(), 1);

        Project loaded(48000);
        QVERIFY2(ProjectSerializer::load(loaded, path, &error), qPrintable(error));
        QCOMPARE(loaded.tempo(), 97.5);
        QCOMPARE(loaded.numerator(), 3);
        QCOMPARE(loaded.keyName(), QStringLiteral("Amin"));
        QVERIFY(loaded.metronomeEnabled());
        QVERIFY(loaded.cycleEnabled());
        QCOMPARE(loaded.cycleStart(), qint64(48000));
        QCOMPARE(loaded.cycleEnd(), qint64(96000));
        QCOMPARE(loaded.master()->volume(), 0.5);
        QCOMPARE(loaded.master()->reverbReturn(), 0.3);
        QVERIFY(!loaded.isModified());

        QCOMPARE(loaded.tracks()->count(), 2);
        const Track *a = loaded.tracks()->at(0);
        QCOMPARE(a->name(), QStringLiteral("Vocals"));
        QVERIFY(a->isMuted());
        QCOMPARE(a->pan(), -0.5);
        QCOMPARE(a->eqMidDb(), 4.5);
        QCOMPARE(a->lowCutFrequency(), 120.0);
        QCOMPARE(a->regionCount(), 2);
        QCOMPARE(a->regions()[0].start, int64_t(1000));
        QCOMPARE(a->regions()[0].offset, int64_t(500));
        QCOMPARE(a->regions()[0].length, int64_t(20000));
        QCOMPARE(a->regions()[0].gain, 0.5f);
        QCOMPARE(a->regions()[0].fadeIn, int64_t(2400));
        QCOMPARE(a->regions()[0].fadeOut, int64_t(4800));
        QCOMPARE(a->regions()[0].clip, a->regions()[1].clip); // still shared
        const AudioClip &clip = *a->regions()[0].clip;
        const AudioClip &source = *original.tracks()->at(0)->regions()[0].clip;
        QCOMPARE(clip.frameCount(), source.frameCount());
        QCOMPARE(clip.channelCount(), 2);
        for (int64_t i = 0; i < clip.frameCount(); i += 997)
            QCOMPARE(clip.channelData(1)[i], source.channelData(1)[i]);
        QVERIFY(loaded.tracks()->at(1)->isSolo());

        // Saving again does not rewrite media.
        const QString wav = media.filePath(media.entryList({"*.wav"}).first());
        const QDateTime stamp = QFileInfo(wav).lastModified();
        QTest::qWait(1100);
        QVERIFY(ProjectSerializer::save(loaded, path, &error));
        QCOMPARE(QFileInfo(wav).lastModified(), stamp);
    }

    void loadAtDifferentSampleRateScalesPositions()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("Rate.gbproj");
        Project original(48000);
        populate(original);
        QVERIFY(ProjectSerializer::save(original, path, nullptr));

        Project loaded(44100);
        QString error;
        QVERIFY2(ProjectSerializer::load(loaded, path, &error), qPrintable(error));
        const Track *a = loaded.tracks()->at(0);
        QCOMPARE(a->regions()[0].start, int64_t(919)); // 1000 * 44100 / 48000
        QCOMPARE(a->regions()[0].fadeIn, int64_t(2205));
        QCOMPARE(a->regions()[0].clip->sampleRate(), 44100);
        QVERIFY(a->regions()[0].isValid());
        QVERIFY(a->regions()[1].isValid());
    }

    void failedLoadLeavesProjectUntouched()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("Broken.gbproj");
        Project original(48000);
        populate(original);
        QVERIFY(ProjectSerializer::save(original, path, nullptr));
        // Remove the media -> load must fail.
        QDir(dir.filePath("Broken Media")).removeRecursively();

        Project target(48000);
        auto t = TrackFactory::createAudioTrack(target);
        t->setName("Keep me");
        target.insertTrack(0, t.release());
        QString error;
        QVERIFY(!ProjectSerializer::load(target, path, &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(target.tracks()->count(), 1);
        QCOMPARE(target.tracks()->at(0)->name(), QStringLiteral("Keep me"));

        QFile junk(dir.filePath("junk.gbproj"));
        QVERIFY(junk.open(QIODevice::WriteOnly));
        junk.write("{ not json");
        junk.close();
        QVERIFY(!ProjectSerializer::load(target, junk.fileName(), &error));
        QCOMPARE(target.tracks()->count(), 1);
    }
};

QTEST_GUILESS_MAIN(TestSerializer)
#include "tst_serializer.moc"
