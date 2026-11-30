#include "SelectionModel.h"

#include "model/Project.h"
#include "model/Track.h"
#include "model/TrackListModel.h"

#include <algorithm>

namespace gb {

SelectionModel::SelectionModel(Project *project, QObject *parent)
    : QObject(parent)
    , m_project(project)
{
    connect(project, &Project::trackRemoved, this, &SelectionModel::onTrackRemoved);
    connect(project, &Project::structureChanged, this, &SelectionModel::validate);
}

int SelectionModel::trackIndex() const
{
    return m_track ? m_project->indexOfTrack(m_track) : -1;
}

QString SelectionModel::regionId() const
{
    return m_regions.isEmpty() ? QString() : m_regions.last().regionId;
}

const AudioRegion *SelectionModel::region() const
{
    if (m_regions.isEmpty())
        return nullptr;
    const Track *t = m_project->trackById(m_regions.last().trackId);
    return t ? t->regionById(m_regions.last().regionId) : nullptr;
}

bool SelectionModel::isSelected(const QString &trackId, const QString &regionId) const
{
    return m_regions.contains(RegionRef{trackId, regionId});
}

bool SelectionModel::exists(const RegionRef &ref) const
{
    const Track *t = m_project->trackById(ref.trackId);
    return t && t->regionById(ref.regionId);
}

void SelectionModel::setTrackInternal(Track *track)
{
    if (track && m_project->indexOfTrack(track) < 0)
        track = nullptr;
    if (track == m_track)
        return;
    m_track = track;
    if (track)
        m_lastIndex = m_project->indexOfTrack(track);
    emit trackChanged();
    emit trackIndexChanged();
}

void SelectionModel::selectTrack(Track *track)
{
    setTrackInternal(track);
    clearRegion();
}

void SelectionModel::selectTrackAt(int index)
{
    selectTrack(m_project->tracks()->at(index));
}

void SelectionModel::selectRegion(Track *track, const QString &regionId)
{
    if (!track || !track->regionById(regionId)) {
        selectTrack(track);
        return;
    }
    setTrackInternal(track);
    const QList<RegionRef> next{RegionRef{track->id(), regionId}};
    if (next == m_regions)
        return;
    m_regions = next;
    emit regionChanged();
}

void SelectionModel::toggleRegion(Track *track, const QString &regionId)
{
    if (!track || !track->regionById(regionId))
        return;
    const RegionRef ref{track->id(), regionId};
    if (m_regions.removeAll(ref) == 0) {
        m_regions.append(ref);
        setTrackInternal(track);
    }
    emit regionChanged();
}

void SelectionModel::setRegions(const QList<RegionRef> &regions)
{
    QList<RegionRef> next;
    for (const RegionRef &r : regions) {
        if (exists(r) && !next.contains(r))
            next.append(r);
    }
    if (!next.isEmpty())
        setTrackInternal(m_project->trackById(next.last().trackId));
    if (next == m_regions)
        return;
    m_regions = next;
    emit regionChanged();
}

void SelectionModel::selectAllRegions()
{
    QList<RegionRef> all;
    for (const Track *t : m_project->tracks()->tracks()) {
        for (const AudioRegion &r : t->regions())
            all.append(RegionRef{t->id(), r.id});
    }
    // Keep the current primary region primary.
    if (!m_regions.isEmpty() && all.removeAll(m_regions.last()) > 0)
        all.append(m_regions.last());
    setRegions(all);
}

void SelectionModel::clearRegion()
{
    if (m_regions.isEmpty())
        return;
    m_regions.clear();
    emit regionChanged();
}

void SelectionModel::clear()
{
    clearRegion();
    if (m_track) {
        m_track = nullptr;
        emit trackChanged();
        emit trackIndexChanged();
    }
    m_lastIndex = 0;
}

void SelectionModel::onTrackRemoved(Track *track)
{
    const QString id = track->id();
    const qsizetype removed = m_regions.removeIf([&id](const RegionRef &r) { return r.trackId == id; });
    if (track == m_track) {
        m_track = nullptr;
        const int count = m_project->tracks()->count();
        if (count > 0)
            m_track = m_project->tracks()->at(std::clamp(m_lastIndex, 0, count - 1));
        emit trackChanged();
        emit trackIndexChanged();
    }
    if (removed > 0)
        emit regionChanged();
}

void SelectionModel::validate()
{
    if (m_track) {
        const int index = m_project->indexOfTrack(m_track);
        if (index >= 0)
            m_lastIndex = index;
        else
            onTrackRemoved(m_track);
    }
    const qsizetype removed = m_regions.removeIf([this](const RegionRef &r) { return !exists(r); });
    if (removed > 0)
        emit regionChanged();
    // Tracks inserted/removed/moved before the selected one shift its index.
    emit trackIndexChanged();
}

} // namespace gb
