#pragma once

#include <QObject>
#include <QString>

namespace gb {

class AudioEngine;
class Project;

/// Observer that keeps the real-time renderer in sync with the document model:
/// rebuilds and publishes render graphs (coalesced) and forwards timing, cycle and
/// metronome settings.
class EngineSync : public QObject
{
    Q_OBJECT

public:
    EngineSync(Project *project, AudioEngine *engine, QObject *parent = nullptr);

    /// Track that currently receives the live input ("" = none).
    void setInputTrackId(const QString &trackId);
    QString inputTrackId() const { return m_inputTrackId; }

    /// Publishes a new graph right away (instead of on the next event loop turn).
    void rebuildNow();

private:
    void scheduleRebuild();
    void pushTiming();
    void pushCycle();
    void pushMetronome();

    Project *m_project;
    AudioEngine *m_engine;
    QString m_inputTrackId;
    bool m_rebuildPending = false;
};

} // namespace gb
