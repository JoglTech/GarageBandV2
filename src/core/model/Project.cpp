#include "Project.h"

#include "MasterChannel.h"
#include "Track.h"
#include "TrackListModel.h"

#include <QFileInfo>

#include <algorithm>
#include <cmath>

namespace gb {

Project::Project(int sampleRate, std::shared_ptr<MasterParameters> masterParameters, QObject *parent)
    : QObject(parent)
    , m_sampleRate(sampleRate > 0 ? sampleRate : 48000)
    , m_master(new MasterChannel(std::move(masterParameters), this))
    , m_tracks(new TrackListModel(this))
{
    connect(m_master, &MasterChannel::contentChanged, this, &Project::markModified);
    clear();
}

Project::~Project()
{
    // Tracks are QObject children and are deleted automatically.
}

void Project::setTempo(double bpm)
{
    bpm = std::clamp(bpm, 20.0, 300.0);
    if (std::abs(bpm - m_tempo) < 1e-9)
        return;
    m_tempo = bpm;
    emit timingChanged();
    markModified();
}

void Project::setTimeSignature(int numerator, int denominator)
{
    numerator = std::clamp(numerator, 1, 16);
    if (denominator != 2 && denominator != 4 && denominator != 8 && denominator != 16)
        denominator = 4;
    if (numerator == m_numerator && denominator == m_denominator)
        return;
    m_numerator = numerator;
    m_denominator = denominator;
    emit timingChanged();
    markModified();
}

void Project::setKeyName(const QString &key)
{
    if (key.isEmpty() || key == m_keyName)
        return;
    m_keyName = key;
    emit keyNameChanged();
    markModified();
}

void Project::setCycleEnabled(bool enabled)
{
    if (enabled == m_cycleEnabled)
        return;
    m_cycleEnabled = enabled;
    emit cycleChanged();
    markModified();
}

void Project::setCycleRange(qint64 start, qint64 end)
{
    start = std::max<qint64>(0, start);
    if (end <= start)
        return;
    if (start == m_cycleStart && end == m_cycleEnd)
        return;
    m_cycleStart = start;
    m_cycleEnd = end;
    emit cycleChanged();
    markModified();
}

void Project::setMetronomeEnabled(bool enabled)
{
    if (enabled == m_metronomeEnabled)
        return;
    m_metronomeEnabled = enabled;
    emit metronomeChanged();
    markModified();
}

void Project::setCountInEnabled(bool enabled)
{
    if (enabled == m_countInEnabled)
        return;
    m_countInEnabled = enabled;
    emit metronomeChanged();
    markModified();
}

Track *Project::trackById(const QString &id) const
{
    for (Track *t : m_tracks->tracks()) {
        if (t->id() == id)
            return t;
    }
    return nullptr;
}

int Project::indexOfTrack(const Track *track) const
{
    return m_tracks->indexOf(track);
}

void Project::attachTrack(Track *track)
{
    track->setParent(this);
    connect(track, &Track::regionsChanged, this, &Project::structureChanged);
    connect(track, &Track::contentChanged, this, &Project::markModified);
    connect(track, &Track::armedChanged, this, &Project::inputRoutingChanged);
    connect(track, &Track::monitoringChanged, this, &Project::inputRoutingChanged);
    connect(track, &Track::inputChanged, this, &Project::inputRoutingChanged);
    connect(track, &Track::recordLevelChanged, this, &Project::inputRoutingChanged);
}

void Project::detachTrack(Track *track)
{
    disconnect(track, nullptr, this, nullptr);
    track->setParent(nullptr);
}

void Project::insertTrack(int index, Track *track)
{
    if (!track || m_tracks->indexOf(track) >= 0)
        return;
    attachTrack(track);
    m_tracks->insert(index, track);
    emit trackInserted(track);
    emit structureChanged();
    if (track->isArmed() || track->isMonitoring())
        emit inputRoutingChanged();
    markModified();
}

Track *Project::takeTrack(int index)
{
    Track *track = m_tracks->take(index);
    if (!track)
        return nullptr;
    detachTrack(track);
    emit trackRemoved(track);
    emit structureChanged();
    emit inputRoutingChanged();
    markModified();
    return track;
}

bool Project::moveTrack(int from, int to)
{
    if (!m_tracks->move(from, to))
        return false;
    emit structureChanged();
    markModified();
    return true;
}

Track *Project::armedTrack() const
{
    for (Track *t : m_tracks->tracks()) {
        if (t->isArmed())
            return t;
    }
    return nullptr;
}

int64_t Project::songEnd() const
{
    int64_t end = 0;
    for (const Track *t : m_tracks->tracks())
        end = std::max(end, t->endSample());
    return end;
}

void Project::setFilePath(const QString &path)
{
    if (path == m_filePath)
        return;
    m_filePath = path;
    emit filePathChanged();
}

QString Project::title() const
{
    return m_filePath.isEmpty() ? tr("Untitled") : QFileInfo(m_filePath).completeBaseName();
}

void Project::setModified(bool modified)
{
    if (modified == m_modified)
        return;
    m_modified = modified;
    emit modifiedChanged();
}

void Project::clear()
{
    const QList<Track *> old = m_tracks->takeAll();
    for (Track *t : old) {
        detachTrack(t);
        emit trackRemoved(t);
        delete t;
    }

    m_tempo = kDefaultTempo;
    m_numerator = 4;
    m_denominator = 4;
    m_keyName = QStringLiteral("Cmaj");
    m_metronomeEnabled = false;
    m_countInEnabled = false;
    m_cycleEnabled = false;
    const TimeGrid g = grid();
    m_cycleStart = 0;
    m_cycleEnd = g.sampleAtBar(5.0);
    m_master->resetToDefaults();
    m_clipFiles.clear();
    m_filePath.clear();

    emit timingChanged();
    emit keyNameChanged();
    emit cycleChanged();
    emit metronomeChanged();
    emit filePathChanged();
    emit structureChanged();
    emit inputRoutingChanged();
    setModified(false);
}

} // namespace gb
