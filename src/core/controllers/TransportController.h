#pragma once

#include "model/AudioClip.h"

#include <QObject>
#include <QString>
#include <QList>
#include <QStringList>
#include <QTimer>

#include <cstdint>

QT_BEGIN_NAMESPACE
class QUndoStack;
QT_END_NAMESPACE

namespace gb {

class AudioEngine;
class InputRouter;
class Project;
class SelectionModel;
class Track;

/// Transport (play / stop / record / cycle / metronome) and the LCD display state.
class TransportController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool playing READ isPlaying NOTIFY playingChanged)
    Q_PROPERTY(bool recording READ isRecording NOTIFY recordingChanged)
    Q_PROPERTY(qint64 position READ position NOTIFY positionChanged)
    Q_PROPERTY(int bar READ bar NOTIFY positionChanged)
    Q_PROPERTY(int beat READ beat NOTIFY positionChanged)
    Q_PROPERTY(QString barText READ barText NOTIFY positionChanged)
    Q_PROPERTY(QString barPadding READ barPadding NOTIFY positionChanged)
    Q_PROPERTY(QString tempoText READ tempoText NOTIFY tempoTextChanged)
    Q_PROPERTY(QString clockText READ clockText NOTIFY positionChanged)
    Q_PROPERTY(bool showClock READ showClock WRITE setShowClock NOTIFY showClockChanged)
    Q_PROPERTY(qint64 recordStart READ recordStart NOTIFY recordingChanged)
    Q_PROPERTY(QString recordTrackId READ recordTrackId NOTIFY recordingChanged)
    Q_PROPERTY(QStringList keyNames READ keyNames CONSTANT)
    Q_PROPERTY(QStringList timeSignatures READ timeSignatures CONSTANT)
    Q_PROPERTY(QString timeSignatureText READ timeSignatureText NOTIFY timeSignatureTextChanged)

public:
    TransportController(Project *project, AudioEngine *engine, QUndoStack *undoStack, SelectionModel *selection,
                        InputRouter *inputRouter, QObject *parent = nullptr);

    bool isPlaying() const { return m_playing; }
    bool isRecording() const { return m_recording; }
    qint64 position() const { return m_position; }
    int bar() const;
    int beat() const;
    /// Bar number without padding ("3", "12", "-1" during count-in).
    QString barText() const;
    /// Dimmed leading zeros shown in front of barText ("00" for bar 3).
    QString barPadding() const;
    QString tempoText() const;
    QString clockText() const;
    bool showClock() const { return m_showClock; }
    void setShowClock(bool show);
    qint64 recordStart() const { return m_recordStart; }
    QString recordTrackId() const { return m_recording ? m_recordTrackId : QString(); }
    QStringList keyNames() const;
    QStringList timeSignatures() const;
    QString timeSignatureText() const;

    Q_INVOKABLE void play();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void togglePlay();
    Q_INVOKABLE void toggleRecord();
    Q_INVOKABLE void goToStart();
    Q_INVOKABLE void rewind();
    Q_INVOKABLE void fastForward();
    Q_INVOKABLE void seek(qint64 position);
    Q_INVOKABLE void toggleCycle();
    Q_INVOKABLE void toggleMetronome();
    Q_INVOKABLE void toggleCountIn();

    /// Undoable timing changes.
    Q_INVOKABLE void setTempo(double bpm);
    Q_INVOKABLE void setTimeSignatureText(const QString &signature);
    Q_INVOKABLE void setKey(const QString &key);

signals:
    void playingChanged();
    void recordingChanged();
    void positionChanged();
    void showClockChanged();
    void timeSignatureTextChanged();
    void tempoTextChanged();
    /// A finished take that should become a region.
    void takeRecorded(const QString &trackId, gb::AudioClipPtr clip, qint64 start);
    void errorOccurred(const QString &message);

private:
    void beginRecording(const QString &trackId);
    void finishRecording();
    void onRecordingFinished(gb::AudioClipPtr clip);
    void onTrackRemoved(Track *track);
    void poll();
    void setPlayingState(bool playing);
    void moveByBars(int bars);

    Project *m_project;
    AudioEngine *m_engine;
    QUndoStack *m_undoStack;
    SelectionModel *m_selection;
    InputRouter *m_inputRouter;

    QTimer m_pollTimer;
    bool m_playing = false;
    bool m_recording = false;
    bool m_recordRequestPending = false;
    bool m_showClock = false;
    qint64 m_position = 0;
    qint64 m_recordStart = 0;
    QString m_recordTrackId;

    /// Takes whose audio has been requested from the engine but not yet delivered (FIFO).
    struct PendingTake
    {
        QString trackId;
        qint64 start = 0;
    };
    QList<PendingTake> m_pendingTakes;
};

} // namespace gb
