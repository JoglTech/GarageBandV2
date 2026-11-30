#pragma once

#include "model/Track.h"
#include <QList>
#include <QObject>

#include <functional>

namespace gb {

class AudioEngine;
class EngineSync;
class Project;

/// Decides which track receives the live audio input (the armed track, otherwise
/// the first track with input monitoring), asks for microphone permission and
/// opens/closes the input device accordingly.
class InputRouter : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool inputActive READ isInputActive NOTIFY inputActiveChanged)

public:
    InputRouter(Project *project, AudioEngine *engine, EngineSync *sync, QObject *parent = nullptr);

    bool isInputActive() const { return m_inputActive; }

    /// Toggles record-enable; arming is exclusive (one armed track at a time).
    Q_INVOKABLE void toggleArm(gb::Track *track);

    /// Arms @p track exclusively and opens its input. @p ready is called once with
    /// true when the input is live, or false if that is not possible.
    void prepareRecording(Track *track, std::function<void(bool)> ready);

    /// While locked (during recording) arming and device changes are ignored so the
    /// running take cannot be interrupted; only the input gain follows the track.
    void setLocked(bool locked);

signals:
    void inputActiveChanged();
    void errorOccurred(const QString &message);

private:
    void armExclusive(Track *track);
    void update();
    Track *desiredInputTrack() const;
    void setInputActive(bool active);
    void flushWaiting(bool ok);
    void onPermissionResult(bool granted);

    Project *m_project;
    AudioEngine *m_engine;
    EngineSync *m_sync;
    bool m_inputActive = false;
    bool m_permissionGranted = false;
    bool m_permissionPending = false;
    bool m_batchUpdate = false;
    bool m_locked = false;
    QList<std::function<void(bool)>> m_waiting;
};

} // namespace gb
