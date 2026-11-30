#pragma once

#include "model/AudioRegion.h"
#include "model/Track.h"

#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>

namespace gb {

class Project;

/// Identifies a region on a track (regions can move between tracks, so both ids are needed).
struct RegionRef
{
    QString trackId;
    QString regionId;
    bool operator==(const RegionRef &) const = default;
};

/// Current track and region selection. Several regions (on several tracks) can be
/// selected; the most recently clicked one is the "primary" region.
class SelectionModel : public QObject
{
    Q_OBJECT
    Q_PROPERTY(gb::Track *track READ track NOTIFY trackChanged)
    Q_PROPERTY(int trackIndex READ trackIndex NOTIFY trackIndexChanged)
    Q_PROPERTY(QString regionId READ regionId NOTIFY regionChanged)
    Q_PROPERTY(bool hasRegion READ hasRegion NOTIFY regionChanged)
    Q_PROPERTY(int regionCount READ regionCount NOTIFY regionChanged)

public:
    explicit SelectionModel(Project *project, QObject *parent = nullptr);

    Track *track() const { return m_track; }
    int trackIndex() const;
    /// Id of the primary selected region ("" if none).
    QString regionId() const;
    bool hasRegion() const { return !m_regions.isEmpty(); }
    int regionCount() const { return static_cast<int>(m_regions.size()); }

    /// The primary region (nullptr if none). Valid until the next model change.
    const AudioRegion *region() const;
    /// All selected regions (primary last).
    const QList<RegionRef> &regions() const { return m_regions; }
    bool isSelected(const QString &trackId, const QString &regionId) const;

    Q_INVOKABLE void selectTrack(gb::Track *track);
    Q_INVOKABLE void selectTrackAt(int index);
    /// Selects exactly this region (and its track).
    void selectRegion(Track *track, const QString &regionId);
    /// Adds the region to the selection or removes it (Shift/Cmd-click).
    void toggleRegion(Track *track, const QString &regionId);
    /// Replaces the region selection; the last entry becomes primary.
    void setRegions(const QList<RegionRef> &regions);
    /// Selects every region of the song.
    Q_INVOKABLE void selectAllRegions();
    Q_INVOKABLE void clearRegion();
    void clear();

signals:
    void trackChanged();
    void trackIndexChanged();
    void regionChanged();

private:
    void onTrackRemoved(Track *track);
    void validate();
    bool exists(const RegionRef &ref) const;
    void setTrackInternal(Track *track);

    Project *m_project;
    QPointer<Track> m_track;
    QList<RegionRef> m_regions;
    int m_lastIndex = 0;
};

} // namespace gb
