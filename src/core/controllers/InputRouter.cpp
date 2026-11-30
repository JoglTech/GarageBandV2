#include "InputRouter.h"

#include "EngineSync.h"
#include "Permissions.h"
#include "audio/AudioEngine.h"
#include "model/Project.h"
#include "model/Track.h"
#include "model/TrackListModel.h"

namespace gb {

InputRouter::InputRouter(Project *project, AudioEngine *engine, EngineSync *sync, QObject *parent)
    : QObject(parent)
    , m_project(project)
    , m_engine(engine)
    , m_sync(sync)
{
    connect(project, &Project::inputRoutingChanged, this, &InputRouter::update);
}

void InputRouter::setLocked(bool locked)
{
    if (locked == m_locked)
        return;
    m_locked = locked;
    if (!locked)
        update(); // apply anything that changed while locked
}

void InputRouter::toggleArm(Track *track)
{
    if (!track || m_locked)
        return;
    if (track->isArmed()) {
        track->setArmed(false);
        return;
    }
    armExclusive(track);
}

void InputRouter::armExclusive(Track *track)
{
    m_batchUpdate = true;
    for (Track *t : m_project->tracks()->tracks())
        t->setArmed(t == track);
    m_batchUpdate = false;
    update();
}

void InputRouter::prepareRecording(Track *track, std::function<void(bool)> ready)
{
    if (!track) {
        ready(false);
        return;
    }
    m_waiting.append(std::move(ready));
    if (!track->isArmed())
        armExclusive(track);
    else
        update();
}

Track *InputRouter::desiredInputTrack() const
{
    if (Track *armed = m_project->armedTrack())
        return armed;
    for (Track *t : m_project->tracks()->tracks()) {
        if (t->isMonitoring())
            return t;
    }
    return nullptr;
}

void InputRouter::setInputActive(bool active)
{
    if (active == m_inputActive)
        return;
    m_inputActive = active;
    emit inputActiveChanged();
}

void InputRouter::flushWaiting(bool ok)
{
    const auto waiting = std::move(m_waiting);
    m_waiting.clear();
    for (const auto &callback : waiting)
        callback(ok);
}

void InputRouter::onPermissionResult(bool granted)
{
    m_permissionPending = false;
    m_permissionGranted = granted;
    if (granted) {
        update();
        return;
    }

    emit errorOccurred(tr("Microphone access was denied. Allow Thomis GaragenBand to use the microphone "
                          "in your system's privacy settings to record."));
    m_batchUpdate = true;
    for (Track *t : m_project->tracks()->tracks()) {
        t->setArmed(false);
        t->setMonitoring(false);
    }
    m_batchUpdate = false;
    m_engine->closeInput();
    m_sync->setInputTrackId(QString());
    setInputActive(false);
    flushWaiting(false);
}

void InputRouter::update()
{
    if (m_batchUpdate)
        return;

    if (m_locked) {
        if (Track *armed = m_project->armedTrack())
            m_engine->setInputGain(armed->recordGain());
        return;
    }

    Track *track = desiredInputTrack();
    if (!track) {
        m_engine->closeInput();
        m_sync->setInputTrackId(QString());
        setInputActive(false);
        flushWaiting(false);
        return;
    }

    if (!m_permissionGranted) {
        if (!m_permissionPending) {
            m_permissionPending = true;
            Permissions::requestMicrophone(this, [this](bool granted) { onPermissionResult(granted); });
        }
        return; // update() runs again once permission is known
    }

    m_engine->openInput(track->inputDeviceId(), track->inputChannel());
    m_engine->setInputGain(track->recordGain());
    m_sync->setInputTrackId(track->id());
    setInputActive(m_engine->isInputOpen());
    flushWaiting(m_engine->isInputOpen());
}

} // namespace gb
