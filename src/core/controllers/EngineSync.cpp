#include "EngineSync.h"

#include "audio/AudioEngine.h"
#include "audio/RenderGraphBuilder.h"
#include "model/Project.h"

#include <QTimer>

namespace gb {

EngineSync::EngineSync(Project *project, AudioEngine *engine, QObject *parent)
    : QObject(parent)
    , m_project(project)
    , m_engine(engine)
{
    connect(project, &Project::structureChanged, this, &EngineSync::scheduleRebuild);
    connect(project, &Project::timingChanged, this, &EngineSync::pushTiming);
    connect(project, &Project::cycleChanged, this, &EngineSync::pushCycle);
    connect(project, &Project::metronomeChanged, this, &EngineSync::pushMetronome);

    pushTiming();
    pushCycle();
    pushMetronome();
    rebuildNow();
}

void EngineSync::setInputTrackId(const QString &trackId)
{
    if (trackId == m_inputTrackId)
        return;
    m_inputTrackId = trackId;
    rebuildNow();
}

void EngineSync::scheduleRebuild()
{
    if (m_rebuildPending)
        return;
    m_rebuildPending = true;
    QTimer::singleShot(0, this, [this] {
        if (m_rebuildPending)
            rebuildNow();
    });
}

void EngineSync::rebuildNow()
{
    m_rebuildPending = false;
    m_engine->renderer().setGraph(RenderGraphBuilder::buildLive(*m_project, m_inputTrackId));
}

void EngineSync::pushTiming()
{
    const TimeGrid grid = m_project->grid();
    m_engine->renderer().setTiming(grid.samplesPerBeat(), grid.numerator());
}

void EngineSync::pushCycle()
{
    m_engine->renderer().setCycle(m_project->cycleEnabled(), m_project->cycleStart(), m_project->cycleEnd());
}

void EngineSync::pushMetronome()
{
    m_engine->renderer().setMetronomeEnabled(m_project->metronomeEnabled());
}

} // namespace gb
