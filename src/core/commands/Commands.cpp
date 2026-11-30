#include "Commands.h"

#include "model/Project.h"
#include "model/Track.h"

#include <QObject>

namespace gb {

// ---------------------------------------------------------------- RegionEditCommand

RegionEditCommand::RegionEditCommand(Project *project, const QString &text, std::vector<Change> changes)
    : QUndoCommand(text)
    , m_project(project)
    , m_changes(std::move(changes))
{
}

void RegionEditCommand::apply(bool forward)
{
    for (const Change &change : m_changes) {
        if (Track *track = m_project->trackById(change.trackId))
            track->setRegions(forward ? change.after : change.before);
    }
}

void RegionEditCommand::redo()
{
    apply(true);
}

void RegionEditCommand::undo()
{
    apply(false);
}

// ---------------------------------------------------------------- AddTrackCommand

AddTrackCommand::AddTrackCommand(Project *project, std::unique_ptr<Track> track, int index)
    : QUndoCommand(QObject::tr("New Track"))
    , m_project(project)
    , m_owned(std::move(track))
    , m_raw(m_owned.get())
    , m_index(index)
{
}

AddTrackCommand::~AddTrackCommand() = default;

void AddTrackCommand::redo()
{
    if (m_owned)
        m_project->insertTrack(m_index, m_owned.release());
}

void AddTrackCommand::undo()
{
    const int index = m_project->indexOfTrack(m_raw);
    if (index >= 0)
        m_owned.reset(m_project->takeTrack(index));
}

// ---------------------------------------------------------------- RemoveTrackCommand

RemoveTrackCommand::RemoveTrackCommand(Project *project, Track *track)
    : QUndoCommand(QObject::tr("Delete Track"))
    , m_project(project)
    , m_raw(track)
{
}

RemoveTrackCommand::~RemoveTrackCommand() = default;

void RemoveTrackCommand::redo()
{
    m_index = m_project->indexOfTrack(m_raw);
    if (m_index >= 0)
        m_owned.reset(m_project->takeTrack(m_index));
}

void RemoveTrackCommand::undo()
{
    if (m_owned)
        m_project->insertTrack(m_index, m_owned.release());
}

// ---------------------------------------------------------------- MoveTrackCommand

MoveTrackCommand::MoveTrackCommand(Project *project, const QString &trackId, int toIndex)
    : QUndoCommand(QObject::tr("Move Track"))
    , m_project(project)
    , m_trackId(trackId)
    , m_to(toIndex)
{
}

void MoveTrackCommand::redo()
{
    m_from = m_project->indexOfTrack(m_project->trackById(m_trackId));
    if (m_from >= 0)
        m_project->moveTrack(m_from, m_to);
}

void MoveTrackCommand::undo()
{
    if (m_from >= 0)
        m_project->moveTrack(m_to, m_from);
}

// ---------------------------------------------------------------- RenameTrackCommand

RenameTrackCommand::RenameTrackCommand(Project *project, const QString &trackId, const QString &oldName,
                                       const QString &newName)
    : QUndoCommand(QObject::tr("Rename Track"))
    , m_project(project)
    , m_trackId(trackId)
    , m_oldName(oldName)
    , m_newName(newName)
{
}

void RenameTrackCommand::redo()
{
    if (Track *t = m_project->trackById(m_trackId))
        t->setName(m_newName);
}

void RenameTrackCommand::undo()
{
    if (Track *t = m_project->trackById(m_trackId))
        t->setName(m_oldName);
}

// ---------------------------------------------------------------- ApplyPatchCommand

ApplyPatchCommand::ApplyPatchCommand(Project *project, const QString &trackId, const ChannelPreset &oldPreset,
                                     const QString &oldName, const ChannelPreset &newPreset, const QString &newName)
    : QUndoCommand(QObject::tr("Change Patch"))
    , m_project(project)
    , m_trackId(trackId)
    , m_oldPreset(oldPreset)
    , m_newPreset(newPreset)
    , m_oldName(oldName)
    , m_newName(newName)
{
}

void ApplyPatchCommand::apply(const ChannelPreset &preset, const QString &name)
{
    if (Track *t = m_project->trackById(m_trackId)) {
        t->applyPreset(preset);
        t->setPatchName(name);
    }
}

void ApplyPatchCommand::redo()
{
    apply(m_newPreset, m_newName);
}

void ApplyPatchCommand::undo()
{
    apply(m_oldPreset, m_oldName);
}

} // namespace gb
