#pragma once

#include "dsp/ChannelPreset.h"
#include "model/AudioRegion.h"

#include <QString>
#include <QUndoCommand>

#include <functional>
#include <memory>
#include <vector>

namespace gb {

class Project;
class Track;

/// Unique ids for mergeable commands.
enum CommandId { TempoCommandId = 1000 };

/// Replaces the region lists of one or more tracks. Every region edit (move, trim,
/// split, delete, paste, record, import) is expressed as "before -> after" lists
/// computed by RegionOps, which keeps undo trivially correct.
class RegionEditCommand : public QUndoCommand
{
public:
    struct Change
    {
        QString trackId;
        RegionList before;
        RegionList after;
    };

    RegionEditCommand(Project *project, const QString &text, std::vector<Change> changes);

    void redo() override;
    void undo() override;

private:
    void apply(bool forward);

    Project *m_project;
    std::vector<Change> m_changes;
};

/// Inserts a (new) track. Owns the track while it is not part of the project.
class AddTrackCommand : public QUndoCommand
{
public:
    AddTrackCommand(Project *project, std::unique_ptr<Track> track, int index);
    ~AddTrackCommand() override;

    void redo() override;
    void undo() override;
    Track *track() const { return m_raw; }

private:
    Project *m_project;
    std::unique_ptr<Track> m_owned;
    Track *m_raw;
    int m_index;
};

/// Removes a track. Owns the track while it is removed.
class RemoveTrackCommand : public QUndoCommand
{
public:
    RemoveTrackCommand(Project *project, Track *track);
    ~RemoveTrackCommand() override;

    void redo() override;
    void undo() override;

private:
    Project *m_project;
    std::unique_ptr<Track> m_owned;
    Track *m_raw;
    int m_index = -1;
};

/// Moves a track to another position in the track list.
class MoveTrackCommand : public QUndoCommand
{
public:
    MoveTrackCommand(Project *project, const QString &trackId, int toIndex);
    void redo() override;
    void undo() override;

private:
    Project *m_project;
    QString m_trackId;
    int m_from = -1;
    int m_to;
};

/// Renames a track.
class RenameTrackCommand : public QUndoCommand
{
public:
    RenameTrackCommand(Project *project, const QString &trackId, const QString &oldName, const QString &newName);
    void redo() override;
    void undo() override;

private:
    Project *m_project;
    QString m_trackId;
    QString m_oldName;
    QString m_newName;
};

/// Applies a library patch (channel preset + patch name) to a track.
class ApplyPatchCommand : public QUndoCommand
{
public:
    ApplyPatchCommand(Project *project, const QString &trackId, const ChannelPreset &oldPreset, const QString &oldName,
                      const ChannelPreset &newPreset, const QString &newName);
    void redo() override;
    void undo() override;

private:
    void apply(const ChannelPreset &preset, const QString &name);

    Project *m_project;
    QString m_trackId;
    ChannelPreset m_oldPreset, m_newPreset;
    QString m_oldName, m_newName;
};

/// Generic "set a value" command; consecutive commands with the same id merge
/// (e.g. dragging the tempo produces one undo step).
template<typename T>
class SetValueCommand : public QUndoCommand
{
public:
    SetValueCommand(const QString &text, T oldValue, T newValue, std::function<void(const T &)> setter, int mergeId = -1)
        : QUndoCommand(text)
        , m_old(std::move(oldValue))
        , m_new(std::move(newValue))
        , m_setter(std::move(setter))
        , m_mergeId(mergeId)
    {
    }

    void redo() override { m_setter(m_new); }
    void undo() override { m_setter(m_old); }
    int id() const override { return m_mergeId; }

    bool mergeWith(const QUndoCommand *other) override
    {
        if (other->id() != m_mergeId || m_mergeId < 0)
            return false;
        m_new = static_cast<const SetValueCommand<T> *>(other)->m_new;
        return true;
    }

private:
    T m_old;
    T m_new;
    std::function<void(const T &)> m_setter;
    int m_mergeId;
};

} // namespace gb
