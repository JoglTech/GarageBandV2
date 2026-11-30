#include "TestUtils.h"
#include "controllers/AppController.h"
#include "model/Track.h"

#include <QTest>

using namespace gb;
using namespace gb::test;

// Integration tests of the editing layer (EditController + undo stack) on a
// fully wired AppController.
class TestCommands : public QObject
{
    Q_OBJECT

private:
    static AudioRegion regionAt(AppController &app, int64_t start, int64_t frames = 48000)
    {
        return makeRegion(constantClip(frames, 0.1f, app.project()->sampleRate()), start);
    }

private slots:
    void newSongHasOneCleanTrack()
    {
        AppController app;
        QCOMPARE(app.project()->tracks()->count(), 1);
        QVERIFY(!app.edit()->canUndo());
        QVERIFY(!app.project()->isModified());
        QCOMPARE(app.selection()->track(), app.project()->tracks()->at(0));
    }

    void addTrackUndoRedo()
    {
        AppController app;
        Track *added = app.edit()->addTrack();
        QCOMPARE(app.project()->tracks()->count(), 2);
        QCOMPARE(app.selection()->track(), added);
        QCOMPARE(added->name(), QStringLiteral("Audio 2"));

        app.edit()->undo();
        QCOMPARE(app.project()->tracks()->count(), 1);
        QCOMPARE(app.selection()->track(), app.project()->tracks()->at(0));

        app.edit()->redo();
        QCOMPARE(app.project()->tracks()->count(), 2);
        QCOMPARE(app.project()->tracks()->at(1), added);
    }

    void deleteTrackRestoresRegionsAndPosition()
    {
        AppController app;
        Track *first = app.project()->tracks()->at(0);
        Track *second = app.edit()->addTrack();
        app.edit()->insertRegion(first->id(), regionAt(app, 1000), "insert");
        app.edit()->deleteTrack(first);
        QCOMPARE(app.project()->tracks()->count(), 1);
        QCOMPARE(app.project()->tracks()->at(0), second);

        app.edit()->undo();
        QCOMPARE(app.project()->tracks()->count(), 2);
        QCOMPARE(app.project()->tracks()->at(0), first);
        QCOMPARE(first->regionCount(), 1);
    }

    void moveRegionBetweenTracks()
    {
        AppController app;
        Track *a = app.project()->tracks()->at(0);
        Track *b = app.edit()->addTrack();
        const AudioRegion r = regionAt(app, 0);
        app.edit()->insertRegion(a->id(), r, "insert");

        app.edit()->moveRegion(a->id(), r.id, b->id(), 96000, false);
        QCOMPARE(a->regionCount(), 0);
        QCOMPARE(b->regionCount(), 1);
        QCOMPARE(b->regions().front().start, int64_t(96000));
        QCOMPARE(app.selection()->track(), b);
        QCOMPARE(app.selection()->regionId(), r.id);

        app.edit()->undo();
        QCOMPARE(a->regionCount(), 1);
        QCOMPARE(b->regionCount(), 0);
        QCOMPARE(a->regions().front().start, int64_t(0));

        // Alt-drag copy keeps the original.
        app.edit()->moveRegion(a->id(), r.id, a->id(), 200000, true);
        QCOMPARE(a->regionCount(), 2);
        QVERIFY(a->regions()[0].id != a->regions()[1].id);
    }

    void splitAtPlayhead()
    {
        AppController app;
        Track *t = app.project()->tracks()->at(0);
        const AudioRegion r = regionAt(app, 0, 48000);
        app.edit()->insertRegion(t->id(), r, "insert");
        app.transport()->seek(12000);
        QCOMPARE(app.transport()->position(), qint64(12000));

        app.edit()->splitAtPlayhead();
        QCOMPARE(t->regionCount(), 2);
        QCOMPARE(t->regions()[0].length, int64_t(12000));
        QCOMPARE(t->regions()[1].start, int64_t(12000));
        QCOMPARE(t->regions()[1].offset, int64_t(12000));

        app.edit()->undo();
        QCOMPARE(t->regionCount(), 1);
        QCOMPARE(t->regions()[0].length, int64_t(48000));
    }

    void clipboardAndDuplicate()
    {
        AppController app;
        Track *t = app.project()->tracks()->at(0);
        const AudioRegion r = regionAt(app, 0, 1000);
        app.edit()->insertRegion(t->id(), r, "insert");
        QVERIFY(app.selection()->hasRegion());

        app.edit()->duplicateSelectedRegion();
        QCOMPARE(t->regionCount(), 2);
        QCOMPARE(t->regions()[1].start, int64_t(1000));

        app.edit()->copySelectedRegion();
        QVERIFY(app.edit()->canPaste());
        app.transport()->seek(5000);
        app.edit()->paste();
        QCOMPARE(t->regionCount(), 3);
        QCOMPARE(t->regions()[2].start, int64_t(5000));

        app.edit()->cutSelectedRegion();
        QCOMPARE(t->regionCount(), 2);
        QCOMPARE(app.edit()->undoText(), QStringLiteral("Cut Region"));
        app.edit()->undo();
        QCOMPARE(t->regionCount(), 3);
    }

    void tempoChangesMergeIntoOneUndoStep()
    {
        AppController app;
        app.transport()->setTempo(100);
        app.transport()->setTempo(101);
        app.transport()->setTempo(102);
        QCOMPARE(app.project()->tempo(), 102.0);
        app.edit()->undo();
        QCOMPARE(app.project()->tempo(), 120.0);
        QVERIFY(!app.edit()->canUndo());
    }

    void renameAndTimeSignature()
    {
        AppController app;
        Track *t = app.project()->tracks()->at(0);
        app.edit()->renameTrack(t, "  Vocals ");
        QCOMPARE(t->name(), QStringLiteral("Vocals"));
        app.transport()->setTimeSignatureText("6/8");
        QCOMPARE(app.project()->numerator(), 6);
        QCOMPARE(app.project()->denominator(), 8);
        app.edit()->undo();
        QCOMPARE(app.project()->numerator(), 4);
        app.edit()->undo();
        QCOMPARE(t->name(), QStringLiteral("Audio 1"));
    }

    void applyPatchIsUndoable()
    {
        AppController app;
        Track *t = app.project()->tracks()->at(0);
        const ChannelPreset before = t->preset();
        app.library()->activate(0); // enter "Voice"
        QVERIFY(!app.library()->atRoot());
        const int telephone = app.library()->items().indexOf("Telephone");
        QVERIFY(telephone >= 0);
        app.library()->activate(telephone);
        QCOMPARE(t->patchName(), QStringLiteral("Telephone"));
        QVERIFY(t->preset().lowCutFrequency > 300.0f);
        app.edit()->undo();
        QVERIFY(t->preset() == before);
        QCOMPARE(t->patchName(), QStringLiteral("Natural Vocal"));
    }

    void multiSelectionMoveAcrossTracks()
    {
        AppController app;
        Track *a = app.project()->tracks()->at(0);
        Track *b = app.edit()->addTrack();
        Track *c = app.edit()->addTrack();
        const AudioRegion r1 = regionAt(app, 0, 1000);
        const AudioRegion r2 = regionAt(app, 5000, 1000);
        app.edit()->insertRegion(a->id(), r1, "insert");
        app.edit()->insertRegion(b->id(), r2, "insert");

        app.selection()->selectRegion(a, r1.id);
        app.selection()->toggleRegion(b, r2.id);
        QCOMPARE(app.selection()->regionCount(), 2);

        // Down by one track and right by 2000 samples: a->b and b->c.
        app.edit()->moveRegions(app.selection()->regions(), 2000, 1, false);
        QCOMPARE(a->regionCount(), 0);
        QCOMPARE(b->regionCount(), 1);
        QCOMPARE(c->regionCount(), 1);
        QCOMPARE(b->regions()[0].start, int64_t(2000));
        QCOMPARE(c->regions()[0].start, int64_t(7000));
        QCOMPARE(app.selection()->regionCount(), 2);

        // Moving further down is clamped (c is the last track), left is clamped at 0.
        app.edit()->moveRegions(app.selection()->regions(), -100000, 5, false);
        QCOMPARE(b->regions()[0].start, int64_t(0));
        QCOMPARE(c->regions()[0].start, int64_t(5000));

        app.edit()->undo();
        app.edit()->undo();
        QCOMPARE(a->regionCount(), 1);
        QCOMPARE(b->regionCount(), 1);
        QCOMPARE(c->regionCount(), 0);
        QCOMPARE(a->regions()[0].start, int64_t(0));
    }

    void multiSelectionClipboardKeepsLayout()
    {
        AppController app;
        Track *a = app.project()->tracks()->at(0);
        Track *b = app.edit()->addTrack();
        app.edit()->insertRegion(a->id(), regionAt(app, 1000, 500), "insert");
        app.edit()->insertRegion(b->id(), regionAt(app, 3000, 500), "insert");
        app.selection()->selectAllRegions();
        QCOMPARE(app.selection()->regionCount(), 2);

        app.edit()->copySelectedRegion();
        app.selection()->selectTrack(a);
        app.transport()->seek(10000);
        app.edit()->paste();
        QCOMPARE(a->regionCount(), 2);
        QCOMPARE(b->regionCount(), 2);
        QCOMPARE(a->regions()[1].start, int64_t(10000));
        QCOMPARE(b->regions()[1].start, int64_t(12000)); // relative offset kept
        QCOMPARE(app.selection()->regionCount(), 2);

        app.edit()->deleteSelectedRegion();
        QCOMPARE(a->regionCount(), 1);
        QCOMPARE(b->regionCount(), 1);
        app.edit()->undo();
        QCOMPARE(a->regionCount(), 2);

        // Duplicate a multi-selection: placed right after the selection's end.
        app.selection()->setRegions({RegionRef{a->id(), a->regions()[0].id}, RegionRef{b->id(), b->regions()[0].id}});
        app.edit()->duplicateSelectedRegion();
        QCOMPARE(a->regions()[1].start, int64_t(3500)); // 1000 + (3500 - 1000)
    }

    void splitAllSelectedRegions()
    {
        AppController app;
        Track *a = app.project()->tracks()->at(0);
        Track *b = app.edit()->addTrack();
        app.edit()->insertRegion(a->id(), regionAt(app, 0, 10000), "insert");
        app.edit()->insertRegion(b->id(), regionAt(app, 0, 10000), "insert");
        app.selection()->selectAllRegions();
        app.transport()->seek(4000);
        app.edit()->splitAtPlayhead();
        QCOMPARE(a->regionCount(), 2);
        QCOMPARE(b->regionCount(), 2);
        app.edit()->undo();
        QCOMPARE(a->regionCount(), 1);
        QCOMPARE(b->regionCount(), 1);
    }

    void regionGainAndFadeRemoval()
    {
        AppController app;
        Track *t = app.project()->tracks()->at(0);
        AudioRegion r = regionAt(app, 0, 10000);
        r.fadeIn = 1000;
        app.edit()->insertRegion(t->id(), r, "insert");

        app.edit()->setSelectedRegionsGain(-6.0);
        QVERIFY(std::abs(t->regions()[0].gain - 0.5012f) < 1e-3f);
        QVERIFY(std::abs(app.edit()->selectedRegionGainDb() + 6.0) < 1e-3);
        app.edit()->removeSelectedFades();
        QCOMPARE(t->regions()[0].fadeIn, int64_t(0));
        app.edit()->undo();
        QCOMPARE(t->regions()[0].fadeIn, int64_t(1000));
        app.edit()->undo();
        QCOMPARE(t->regions()[0].gain, 1.0f);
        QVERIFY(app.selection()->hasRegion()); // selection survives the edits
    }

    void moveTrackUndoRedo()
    {
        AppController app;
        Track *a = app.project()->tracks()->at(0);
        Track *b = app.edit()->addTrack();
        Track *c = app.edit()->addTrack();
        app.edit()->moveTrack(c, 0);
        QCOMPARE(app.project()->tracks()->at(0), c);
        QCOMPARE(app.project()->tracks()->at(1), a);
        QCOMPARE(app.project()->tracks()->at(2), b);
        QCOMPARE(app.selection()->trackIndex(), 0); // c stays selected
        app.edit()->undo();
        QCOMPARE(app.project()->tracks()->at(2), c);
        app.edit()->redo();
        QCOMPARE(app.project()->tracks()->at(0), c);
        app.edit()->moveTrack(c, 99); // clamped to the end
        QCOMPARE(app.project()->tracks()->at(2), c);
    }

    void modifiedFlag()
    {
        AppController app;
        QVERIFY(!app.project()->isModified());
        app.project()->tracks()->at(0)->setVolume(0.2);
        QVERIFY(app.project()->isModified());
    }
};

QTEST_MAIN(TestCommands)
#include "tst_commands.moc"
