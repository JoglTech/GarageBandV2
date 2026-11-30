#include "EditController.h"

#include "SelectionModel.h"
#include "TransportController.h"
#include "commands/Commands.h"
#include "dsp/DspMath.h"
#include "model/Project.h"
#include "model/Track.h"
#include "model/TrackFactory.h"
#include "model/TrackListModel.h"

#include <QUndoStack>

#include <algorithm>
#include <limits>

namespace gb {

EditController::EditController(Project *project, QUndoStack *undoStack, SelectionModel *selection,
                               TransportController *transport, QObject *parent)
    : QObject(parent)
    , m_project(project)
    , m_undoStack(undoStack)
    , m_selection(selection)
    , m_transport(transport)
{
    connect(undoStack, &QUndoStack::canUndoChanged, this, &EditController::undoStateChanged);
    connect(undoStack, &QUndoStack::canRedoChanged, this, &EditController::undoStateChanged);
    connect(undoStack, &QUndoStack::undoTextChanged, this, &EditController::undoStateChanged);
    connect(undoStack, &QUndoStack::redoTextChanged, this, &EditController::undoStateChanged);
    connect(transport, &TransportController::recordingChanged, this, &EditController::undoStateChanged);
}

bool EditController::canUndo() const
{
    return m_undoStack->canUndo() && !m_transport->isRecording();
}

bool EditController::canRedo() const
{
    return m_undoStack->canRedo() && !m_transport->isRecording();
}

QString EditController::undoText() const
{
    return m_undoStack->undoText();
}

QString EditController::redoText() const
{
    return m_undoStack->redoText();
}

void EditController::undo()
{
    if (canUndo())
        m_undoStack->undo();
}

void EditController::redo()
{
    if (canRedo())
        m_undoStack->redo();
}

bool EditController::commitRegionLists(const QHash<QString, RegionList> &after, const QString &text)
{
    std::vector<RegionEditCommand::Change> changes;
    for (auto it = after.cbegin(); it != after.cend(); ++it) {
        const Track *track = m_project->trackById(it.key());
        if (!track)
            continue;
        RegionList sorted = it.value();
        RegionOps::sort(sorted);
        if (sorted == track->regions())
            continue;
        changes.push_back({track->id(), track->regions(), std::move(sorted)});
    }
    if (changes.empty())
        return false;
    m_undoStack->push(new RegionEditCommand(m_project, text, std::move(changes)));
    return true;
}

template<typename Fn>
void EditController::modifySelectedRegions(const QString &text, Fn change)
{
    QHash<QString, RegionList> after;
    for (const RegionRef &ref : m_selection->regions()) {
        const Track *track = m_project->trackById(ref.trackId);
        if (!track)
            continue;
        if (!after.contains(ref.trackId))
            after.insert(ref.trackId, track->regions());
        RegionList &list = after[ref.trackId];
        const int index = RegionOps::indexOf(list, ref.regionId);
        if (index >= 0)
            change(list[static_cast<size_t>(index)]);
    }
    const QList<RegionRef> keep = m_selection->regions();
    if (commitRegionLists(after, text))
        m_selection->setRegions(keep);
}

// ---------------------------------------------------------------- tracks

Track *EditController::addTrack()
{
    const int selected = m_selection->trackIndex();
    const int index = selected >= 0 ? selected + 1 : m_project->tracks()->count();
    auto *command = new AddTrackCommand(m_project, TrackFactory::createAudioTrack(*m_project), index);
    Track *track = command->track();
    m_undoStack->push(command);
    m_selection->selectTrack(track);
    return track;
}

void EditController::deleteTrack(Track *track)
{
    if (!track || m_project->indexOfTrack(track) < 0)
        return;
    m_undoStack->push(new RemoveTrackCommand(m_project, track));
}

void EditController::deleteSelectedTrack()
{
    deleteTrack(m_selection->track());
}

void EditController::renameTrack(Track *track, const QString &name)
{
    const QString trimmed = name.trimmed();
    if (!track || trimmed.isEmpty() || trimmed == track->name())
        return;
    m_undoStack->push(new RenameTrackCommand(m_project, track->id(), track->name(), trimmed));
}

void EditController::moveTrack(Track *track, int toIndex)
{
    const int from = m_project->indexOfTrack(track);
    if (from < 0)
        return;
    toIndex = std::clamp(toIndex, 0, m_project->tracks()->count() - 1);
    if (toIndex == from)
        return;
    m_undoStack->push(new MoveTrackCommand(m_project, track->id(), toIndex));
}

void EditController::moveSelectedTrackUp()
{
    if (Track *t = m_selection->track())
        moveTrack(t, m_project->indexOfTrack(t) - 1);
}

void EditController::moveSelectedTrackDown()
{
    if (Track *t = m_selection->track())
        moveTrack(t, m_project->indexOfTrack(t) + 1);
}

// ---------------------------------------------------------------- regions

void EditController::moveRegions(const QList<RegionRef> &regions, int64_t delta, int trackDelta, bool copy,
                                 const QString &text)
{
    struct Item
    {
        Track *source;
        int sourceIndex;
        AudioRegion region;
    };
    std::vector<Item> items;
    int64_t minStart = std::numeric_limits<int64_t>::max();
    int minIndex = std::numeric_limits<int>::max();
    int maxIndex = -1;
    for (const RegionRef &ref : regions) {
        Track *track = m_project->trackById(ref.trackId);
        const AudioRegion *region = track ? track->regionById(ref.regionId) : nullptr;
        if (!region)
            continue;
        const int index = m_project->indexOfTrack(track);
        items.push_back({track, index, *region});
        minStart = std::min(minStart, region->start);
        minIndex = std::min(minIndex, index);
        maxIndex = std::max(maxIndex, index);
    }
    if (items.empty())
        return;

    delta = std::max(delta, -minStart);
    trackDelta = std::clamp(trackDelta, -minIndex, m_project->tracks()->count() - 1 - maxIndex);
    if (!copy && delta == 0 && trackDelta == 0)
        return;

    QHash<QString, RegionList> after;
    auto listFor = [&after](const Track *t) -> RegionList & {
        if (!after.contains(t->id()))
            after.insert(t->id(), t->regions());
        return after[t->id()];
    };

    if (!copy) {
        for (const Item &item : items)
            RegionOps::remove(listFor(item.source), item.region.id);
    }

    QList<RegionRef> newSelection;
    for (const Item &item : items) {
        const Track *target = m_project->tracks()->at(item.sourceIndex + trackDelta);
        AudioRegion moved = item.region;
        moved.start += delta;
        if (copy)
            moved.id = AudioRegion::createId();
        RegionOps::placeWithOverwrite(listFor(target), moved);
        newSelection.append(RegionRef{target->id(), moved.id});
    }

    const QString label = !text.isEmpty() ? text
                          : copy          ? (items.size() > 1 ? tr("Copy Regions") : tr("Copy Region"))
                                          : (items.size() > 1 ? tr("Move Regions") : tr("Move Region"));
    commitRegionLists(after, label);
    m_selection->setRegions(newSelection);
}

void EditController::moveRegion(const QString &sourceTrackId, const QString &regionId, const QString &targetTrackId,
                                int64_t newStart, bool copy)
{
    const Track *source = m_project->trackById(sourceTrackId);
    const Track *target = m_project->trackById(targetTrackId);
    const AudioRegion *region = source ? source->regionById(regionId) : nullptr;
    if (!region || !target)
        return;
    moveRegions({RegionRef{sourceTrackId, regionId}}, newStart - region->start,
                m_project->indexOfTrack(target) - m_project->indexOfTrack(source), copy);
}

void EditController::updateRegion(const QString &trackId, const AudioRegion &region, const QString &text)
{
    Track *track = m_project->trackById(trackId);
    if (!track || !region.isValid())
        return;
    const AudioRegion *current = track->regionById(region.id);
    if (!current || *current == region)
        return;

    RegionList after = track->regions();
    RegionOps::placeWithOverwrite(after, region);
    const QList<RegionRef> keep = m_selection->regions();
    if (commitRegionLists({{track->id(), after}}, text)) {
        if (keep.contains(RegionRef{trackId, region.id}))
            m_selection->setRegions(keep);
        else
            m_selection->selectRegion(track, region.id);
    }
}

void EditController::insertRegion(const QString &trackId, const AudioRegion &region, const QString &text)
{
    Track *track = m_project->trackById(trackId);
    if (!track || !region.isValid())
        return;
    RegionList after = track->regions();
    RegionOps::placeWithOverwrite(after, region);
    if (commitRegionLists({{track->id(), after}}, text))
        m_selection->selectRegion(track, region.id);
}

void EditController::splitAtPlayhead()
{
    const int64_t at = m_transport->position();

    QList<RegionRef> targets;
    for (const RegionRef &ref : m_selection->regions()) {
        const Track *t = m_project->trackById(ref.trackId);
        const AudioRegion *r = t ? t->regionById(ref.regionId) : nullptr;
        if (r && r->contains(at))
            targets.append(ref);
    }
    // Nothing selected under the playhead: split the region of the selected track.
    if (targets.isEmpty()) {
        if (const Track *t = m_selection->track()) {
            for (const AudioRegion &r : t->regions()) {
                if (r.contains(at)) {
                    targets.append(RegionRef{t->id(), r.id});
                    break;
                }
            }
        }
    }

    QHash<QString, RegionList> after;
    QList<RegionRef> newSelection;
    for (const RegionRef &ref : targets) {
        const Track *t = m_project->trackById(ref.trackId);
        if (!after.contains(ref.trackId))
            after.insert(ref.trackId, t->regions());
        RegionList &list = after[ref.trackId];
        const int index = RegionOps::indexOf(list, ref.regionId);
        if (index < 0)
            continue;
        const auto parts = RegionOps::split(list[static_cast<size_t>(index)], at);
        if (!parts)
            continue;
        list[static_cast<size_t>(index)] = parts->first;
        list.push_back(parts->second);
        newSelection.append(RegionRef{ref.trackId, parts->first.id});
    }
    if (commitRegionLists(after, targets.size() > 1 ? tr("Split Regions") : tr("Split Region")))
        m_selection->setRegions(newSelection);
}

void EditController::deleteSelectedRegion()
{
    QHash<QString, RegionList> after;
    for (const RegionRef &ref : m_selection->regions()) {
        const Track *t = m_project->trackById(ref.trackId);
        if (!t)
            continue;
        if (!after.contains(ref.trackId))
            after.insert(ref.trackId, t->regions());
        RegionOps::remove(after[ref.trackId], ref.regionId);
    }
    if (commitRegionLists(after, m_selection->regionCount() > 1 ? tr("Delete Regions") : tr("Delete Region")))
        m_selection->clearRegion();
}

void EditController::copySelectedRegion()
{
    struct Source
    {
        int trackIndex;
        AudioRegion region;
    };
    std::vector<Source> sources;
    int64_t minStart = std::numeric_limits<int64_t>::max();
    int minIndex = std::numeric_limits<int>::max();
    for (const RegionRef &ref : m_selection->regions()) {
        const Track *t = m_project->trackById(ref.trackId);
        const AudioRegion *r = t ? t->regionById(ref.regionId) : nullptr;
        if (!r)
            continue;
        sources.push_back({m_project->indexOfTrack(t), *r});
        minStart = std::min(minStart, r->start);
        minIndex = std::min(minIndex, m_project->indexOfTrack(t));
    }
    if (sources.empty())
        return;

    m_clipboard.clear();
    for (const Source &s : sources) {
        ClipboardEntry entry;
        entry.trackOffset = s.trackIndex - minIndex;
        entry.region = s.region;
        entry.region.start -= minStart;
        m_clipboard.append(entry);
    }
    emit clipboardChanged();
}

void EditController::cutSelectedRegion()
{
    if (!m_selection->hasRegion())
        return;
    copySelectedRegion();
    m_undoStack->beginMacro(m_selection->regionCount() > 1 ? tr("Cut Regions") : tr("Cut Region"));
    deleteSelectedRegion();
    m_undoStack->endMacro();
}

void EditController::paste()
{
    if (m_clipboard.isEmpty())
        return;
    const int baseIndex = m_selection->trackIndex();
    if (baseIndex < 0) {
        emit errorOccurred(tr("Select a track to paste into."));
        return;
    }
    const int64_t at = std::max<int64_t>(0, m_transport->position());
    const int lastIndex = m_project->tracks()->count() - 1;

    QHash<QString, RegionList> after;
    QList<RegionRef> newSelection;
    for (const ClipboardEntry &entry : std::as_const(m_clipboard)) {
        const Track *target = m_project->tracks()->at(std::min(baseIndex + entry.trackOffset, lastIndex));
        AudioRegion region = entry.region;
        region.id = AudioRegion::createId();
        region.start += at;
        if (!after.contains(target->id()))
            after.insert(target->id(), target->regions());
        RegionOps::placeWithOverwrite(after[target->id()], region);
        newSelection.append(RegionRef{target->id(), region.id});
    }
    if (commitRegionLists(after, m_clipboard.size() > 1 ? tr("Paste Regions") : tr("Paste Region")))
        m_selection->setRegions(newSelection);
}

void EditController::duplicateSelectedRegion()
{
    int64_t first = std::numeric_limits<int64_t>::max();
    int64_t last = 0;
    for (const RegionRef &ref : m_selection->regions()) {
        const Track *t = m_project->trackById(ref.trackId);
        if (const AudioRegion *r = t ? t->regionById(ref.regionId) : nullptr) {
            first = std::min(first, r->start);
            last = std::max(last, r->end());
        }
    }
    if (last <= 0)
        return;
    moveRegions(m_selection->regions(), last - first, 0, true,
                m_selection->regionCount() > 1 ? tr("Duplicate Regions") : tr("Duplicate Region"));
}

double EditController::selectedRegionGainDb() const
{
    const AudioRegion *r = m_selection->region();
    return r ? std::max<double>(dsp::gainToDb(r->gain), kMinRegionGainDb) : 0.0;
}

void EditController::setSelectedRegionsGain(double db)
{
    const auto gain = static_cast<float>(dsp::dbToGain(static_cast<float>(std::clamp(db, kMinRegionGainDb, kMaxRegionGainDb))));
    modifySelectedRegions(tr("Region Gain"), [gain](AudioRegion &r) { r.gain = gain; });
}

void EditController::removeSelectedFades()
{
    modifySelectedRegions(tr("Remove Fades"), [](AudioRegion &r) {
        r.fadeIn = 0;
        r.fadeOut = 0;
    });
}

void EditController::applyPatch(Track *track, const ChannelPreset &preset, const QString &patchName)
{
    if (!track)
        return;
    if (track->preset() == preset && track->patchName() == patchName)
        return;
    m_undoStack->push(new ApplyPatchCommand(m_project, track->id(), track->preset(), track->patchName(), preset, patchName));
}

} // namespace gb
