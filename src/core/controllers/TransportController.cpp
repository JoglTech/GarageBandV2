#include "TransportController.h"

#include "InputRouter.h"
#include "SelectionModel.h"
#include "audio/AudioEngine.h"
#include "commands/Commands.h"
#include "model/Project.h"
#include "model/Track.h"

#include <QUndoStack>

#include <algorithm>
#include <cmath>

namespace gb {

namespace {
constexpr int kPollIntervalMs = 30;
}

TransportController::TransportController(Project *project, AudioEngine *engine, QUndoStack *undoStack,
                                         SelectionModel *selection, InputRouter *inputRouter, QObject *parent)
    : QObject(parent)
    , m_project(project)
    , m_engine(engine)
    , m_undoStack(undoStack)
    , m_selection(selection)
    , m_inputRouter(inputRouter)
{
    m_pollTimer.setInterval(kPollIntervalMs);
    m_pollTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_pollTimer, &QTimer::timeout, this, &TransportController::poll);
    m_pollTimer.start();

    connect(engine, &AudioEngine::recordingFinished, this, &TransportController::onRecordingFinished);
    connect(project, &Project::trackRemoved, this, &TransportController::onTrackRemoved);
    connect(project, &Project::timingChanged, this, &TransportController::positionChanged);
    connect(project, &Project::timingChanged, this, &TransportController::timeSignatureTextChanged);
    connect(project, &Project::timingChanged, this, &TransportController::tempoTextChanged);
}

// ---------------------------------------------------------------- display

int TransportController::bar() const
{
    return m_project->grid().positionAt(m_position).bar;
}

int TransportController::beat() const
{
    return m_project->grid().positionAt(m_position).beat;
}

QString TransportController::barText() const
{
    return QString::number(bar());
}

QString TransportController::barPadding() const
{
    const int digits = static_cast<int>(barText().size());
    return (bar() <= 0 || digits >= 3) ? QString() : QString(3 - digits, QLatin1Char('0'));
}

QString TransportController::tempoText() const
{
    const double t = m_project->tempo();
    return std::abs(t - std::round(t)) < 0.05 ? QString::number(std::lround(t)) : QString::number(t, 'f', 1);
}

QString TransportController::clockText() const
{
    return TimeGrid::formatClock(m_position, m_project->sampleRate());
}

void TransportController::setShowClock(bool show)
{
    if (show == m_showClock)
        return;
    m_showClock = show;
    emit showClockChanged();
}

QStringList TransportController::keyNames() const
{
    static const QStringList roots = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    QStringList result;
    for (const QString &r : roots)
        result << r + QStringLiteral("maj");
    for (const QString &r : roots)
        result << r + QStringLiteral("min");
    return result;
}

QStringList TransportController::timeSignatures() const
{
    return {"2/4", "3/4", "4/4", "5/4", "6/4", "7/4", "3/8", "5/8", "6/8", "7/8", "9/8", "12/8"};
}

QString TransportController::timeSignatureText() const
{
    return QStringLiteral("%1/%2").arg(m_project->numerator()).arg(m_project->denominator());
}

// ---------------------------------------------------------------- transport

void TransportController::setPlayingState(bool playing)
{
    if (playing == m_playing)
        return;
    m_playing = playing;
    emit playingChanged();
}

void TransportController::play()
{
    AudioRenderer &renderer = m_engine->renderer();
    if (m_project->cycleEnabled()) {
        const qint64 pos = renderer.position();
        if (pos < m_project->cycleStart() || pos >= m_project->cycleEnd())
            renderer.setPosition(m_project->cycleStart());
    }
    renderer.setPlaying(true);
    setPlayingState(true);
    poll();
}

void TransportController::stop()
{
    m_recordRequestPending = false;
    if (m_recording)
        finishRecording();
    m_engine->renderer().setPlaying(false);
    setPlayingState(false);
    poll();
}

void TransportController::togglePlay()
{
    if (m_playing || m_recording)
        stop();
    else
        play();
}

void TransportController::goToStart()
{
    seek(0);
}

void TransportController::moveByBars(int bars)
{
    const TimeGrid grid = m_project->grid();
    const double barSamples = grid.samplesPerBar();
    double currentBar = static_cast<double>(m_engine->renderer().position()) / barSamples;
    // Snap to the bar line first when we're between bars.
    double target = bars < 0 ? std::ceil(currentBar - 1e-6) + bars : std::floor(currentBar + 1e-6) + bars;
    target = std::max(0.0, target);
    seek(static_cast<qint64>(std::llround(target * barSamples)));
}

void TransportController::rewind()
{
    moveByBars(-1);
}

void TransportController::fastForward()
{
    moveByBars(1);
}

void TransportController::seek(qint64 position)
{
    if (m_recording)
        return; // the playhead is locked while recording
    m_engine->renderer().setPosition(std::max<qint64>(0, position));
    poll();
}

void TransportController::toggleCycle()
{
    m_project->setCycleEnabled(!m_project->cycleEnabled());
}

void TransportController::toggleMetronome()
{
    m_project->setMetronomeEnabled(!m_project->metronomeEnabled());
}

void TransportController::toggleCountIn()
{
    m_project->setCountInEnabled(!m_project->countInEnabled());
}

// ---------------------------------------------------------------- timing (undoable)

void TransportController::setTempo(double bpm)
{
    bpm = std::clamp(bpm, 20.0, 300.0);
    const double old = m_project->tempo();
    if (std::abs(old - bpm) < 1e-6)
        return;
    Project *project = m_project;
    m_undoStack->push(new SetValueCommand<double>(tr("Change Tempo"), old, bpm,
                                                  [project](const double &v) { project->setTempo(v); },
                                                  TempoCommandId));
}

void TransportController::setTimeSignatureText(const QString &signature)
{
    const QStringList parts = signature.split(QLatin1Char('/'));
    if (parts.size() != 2)
        return;
    bool okN = false;
    bool okD = false;
    const int n = parts[0].trimmed().toInt(&okN);
    const int d = parts[1].trimmed().toInt(&okD);
    if (!okN || !okD || n <= 0 || d <= 0)
        return;
    const QString old = timeSignatureText();
    if (old == QStringLiteral("%1/%2").arg(n).arg(d))
        return;

    Project *project = m_project;
    auto setter = [project](const QString &value) {
        const QStringList p = value.split(QLatin1Char('/'));
        project->setTimeSignature(p.value(0).toInt(), p.value(1).toInt());
    };
    m_undoStack->push(new SetValueCommand<QString>(tr("Change Time Signature"), old,
                                                   QStringLiteral("%1/%2").arg(n).arg(d), setter));
}

void TransportController::setKey(const QString &key)
{
    if (key.isEmpty() || key == m_project->keyName())
        return;
    Project *project = m_project;
    m_undoStack->push(new SetValueCommand<QString>(tr("Change Key"), m_project->keyName(), key,
                                                   [project](const QString &v) { project->setKeyName(v); }));
}

// ---------------------------------------------------------------- recording

void TransportController::toggleRecord()
{
    if (m_recording || m_recordRequestPending) {
        stop();
        return;
    }

    Track *track = m_project->armedTrack();
    if (!track)
        track = m_selection->track();
    if (!track) {
        emit errorOccurred(tr("Select or create an audio track to record on."));
        return;
    }

    m_recordRequestPending = true;
    const QString trackId = track->id();
    m_recordTrackId = trackId;
    m_inputRouter->prepareRecording(track, [this, trackId](bool ok) {
        if (!m_recordRequestPending)
            return; // user stopped meanwhile
        m_recordRequestPending = false;
        if (!ok) {
            emit errorOccurred(tr("Recording is not possible: no audio input is available."));
            return;
        }
        beginRecording(trackId);
    });
}

void TransportController::beginRecording(const QString &trackId)
{
    if (!m_project->trackById(trackId))
        return;

    AudioRenderer &renderer = m_engine->renderer();
    const bool wasPlaying = renderer.isPlaying();
    const qint64 start = std::max<qint64>(0, renderer.position());
    const bool countIn = !wasPlaying && m_project->countInEnabled();

    if (countIn) {
        const auto bar = static_cast<qint64>(std::llround(m_project->grid().samplesPerBar()));
        renderer.setCountInEnd(start);
        renderer.setPosition(start - bar);
    } else {
        renderer.setCountInEnd(AudioRenderer::kNoPosition);
        if (start != renderer.position())
            renderer.setPosition(start);
    }

    renderer.setRecording(true);
    m_engine->startRecording(start, countIn);
    renderer.setPlaying(true);

    m_recordStart = start;
    m_recordTrackId = trackId;
    m_recording = true;
    m_inputRouter->setLocked(true);
    setPlayingState(true);
    emit recordingChanged();
    poll();
}

void TransportController::finishRecording()
{
    m_recording = false;
    m_pendingTakes.append({m_recordTrackId, m_recordStart});
    m_engine->stopRecording();
    m_inputRouter->setLocked(false);
    AudioRenderer &renderer = m_engine->renderer();
    renderer.setRecording(false);
    renderer.setCountInEnd(AudioRenderer::kNoPosition);
    emit recordingChanged();
}

void TransportController::onRecordingFinished(AudioClipPtr clip)
{
    if (m_pendingTakes.isEmpty())
        return;
    const PendingTake take = m_pendingTakes.takeFirst();
    if (!clip || clip->frameCount() <= 0)
        return;
    if (!m_project->trackById(take.trackId))
        return; // the track was deleted meanwhile
    emit takeRecorded(take.trackId, clip, take.start);
}

void TransportController::onTrackRemoved(Track *track)
{
    if ((m_recording || m_recordRequestPending) && track->id() == m_recordTrackId)
        stop();
}

void TransportController::poll()
{
    const qint64 pos = m_engine->renderer().position();
    if (pos != m_position) {
        m_position = pos;
        emit positionChanged();
    }
}

} // namespace gb
