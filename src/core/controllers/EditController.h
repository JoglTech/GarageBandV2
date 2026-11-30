#pragma once

#include "controllers/SelectionModel.h"
#include "dsp/ChannelPreset.h"
#include "model/AudioRegion.h"
#include "model/Track.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QString>

QT_BEGIN_NAMESPACE
class QUndoStack;
QT_END_NAMESPACE

namespace gb {

class Project;
class TransportController;

/// All undoable editing operations on tracks and regions. Each operation computes
/// the new state with RegionOps and pushes a command onto the undo stack.
/// Region operations act on the whole selection (see SelectionModel).
class EditController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY undoStateChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY undoStateChanged)
    Q_PROPERTY(QString undoText READ undoText NOTIFY undoStateChanged)
    Q_PROPERTY(QString redoText READ redoText NOTIFY undoStateChanged)
    Q_PROPERTY(bool canPaste READ canPaste NOTIFY clipboardChanged)

public:
    static constexpr double kMinRegionGainDb = -40.0;
    static constexpr double kMaxRegionGainDb = 12.0;

    EditController(Project *project, QUndoStack *undoStack, SelectionModel *selection,
                   TransportController *transport, QObject *parent = nullptr);

    bool canUndo() const;
    bool canRedo() const;
    QString undoText() const;
    QString redoText() const;
    bool canPaste() const { return !m_clipboard.isEmpty(); }

    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();

    // ---- Tracks
    Q_INVOKABLE gb::Track *addTrack();
    Q_INVOKABLE void deleteTrack(gb::Track *track);
    Q_INVOKABLE void deleteSelectedTrack();
    Q_INVOKABLE void renameTrack(gb::Track *track, const QString &name);
    /// Moves @p track to position @p toIndex (clamped).
    Q_INVOKABLE void moveTrack(gb::Track *track, int toIndex);
    Q_INVOKABLE void moveSelectedTrackUp();
    Q_INVOKABLE void moveSelectedTrackDown();

    // ---- Regions (act on all selected regions)
    Q_INVOKABLE void splitAtPlayhead();
    Q_INVOKABLE void deleteSelectedRegion();
    Q_INVOKABLE void copySelectedRegion();
    Q_INVOKABLE void cutSelectedRegion();
    Q_INVOKABLE void paste();
    Q_INVOKABLE void duplicateSelectedRegion();
    /// Gain of the primary selected region in dB.
    Q_INVOKABLE double selectedRegionGainDb() const;
    Q_INVOKABLE void setSelectedRegionsGain(double db);
    Q_INVOKABLE void removeSelectedFades();

    /// Moves (or copies) @p regions by @p delta samples and @p trackDelta tracks,
    /// overwriting whatever lies underneath. The shift is clamped so that every
    /// region stays at a position >= 0 and on an existing track.
    void moveRegions(const QList<RegionRef> &regions, int64_t delta, int trackDelta, bool copy,
                     const QString &text = {});
    /// Convenience for a single region.
    void moveRegion(const QString &sourceTrackId, const QString &regionId, const QString &targetTrackId,
                    int64_t newStart, bool copy);
    /// Replaces a region with an edited version (trimmed, faded, ...).
    void updateRegion(const QString &trackId, const AudioRegion &region, const QString &text);
    /// Places a new region (recording, import) and selects it.
    void insertRegion(const QString &trackId, const AudioRegion &region, const QString &text);

    /// Applies a library patch to @p track (undoable).
    void applyPatch(Track *track, const ChannelPreset &preset, const QString &patchName);

signals:
    void undoStateChanged();
    void clipboardChanged();
    void errorOccurred(const QString &message);

private:
    /// Pushes one undo command that replaces the region lists of the given tracks.
    bool commitRegionLists(const QHash<QString, RegionList> &after, const QString &text);
    /// Applies @p change to every selected region (one undo step).
    template<typename Fn>
    void modifySelectedRegions(const QString &text, Fn change);

    struct ClipboardEntry
    {
        int trackOffset = 0; ///< relative to the top-most copied track
        AudioRegion region;  ///< start relative to the earliest copied region
    };

    Project *m_project;
    QUndoStack *m_undoStack;
    SelectionModel *m_selection;
    TransportController *m_transport;
    QList<ClipboardEntry> m_clipboard;
};

} // namespace gb
