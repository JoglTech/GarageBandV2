#pragma once

#include "AudioRenderer.h"
#include "model/AudioClip.h"

#include <QAudioDevice>
#include <QAudioFormat>
#include <QObject>
#include <QThread>

#include <memory>

QT_BEGIN_NAMESPACE
class QMediaDevices;
QT_END_NAMESPACE

namespace gb {

class AudioDeviceIO;

/// GUI-thread facade of the audio system (Facade pattern).
///
/// Owns the renderer and a dedicated I/O thread in which the Qt audio devices live.
/// All device operations are forwarded to that thread; the renderer itself is
/// controlled lock-free from the GUI thread.
class AudioEngine : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString outputDeviceName READ outputDeviceName NOTIFY outputDeviceChanged)
    Q_PROPERTY(bool outputAvailable READ isOutputAvailable NOTIFY outputDeviceChanged)

public:
    explicit AudioEngine(QObject *parent = nullptr);
    ~AudioEngine() override;

    /// Opens the default output device. Safe to call once; returns false if no device exists.
    bool start();

    int sampleRate() const { return m_format.sampleRate(); }
    QString outputDeviceName() const { return m_outputDevice.description(); }
    bool isOutputAvailable() const { return !m_outputDevice.isNull(); }

    AudioRenderer &renderer() { return *m_renderer; }
    std::shared_ptr<MasterParameters> masterParameters() const { return m_master; }

    // ---- Input / recording -----------------------------------------------------
    /// Opens @p deviceId (empty = default input) and routes channel @p channel to the
    /// renderer's input buffer. Re-opening with the same settings is a no-op.
    void openInput(const QString &deviceId, int channel);
    void closeInput();
    bool isInputOpen() const { return m_inputOpen; }
    void setInputGain(float gain);

    void startRecording(int64_t recordStart, bool waitForPosition);
    /// Finishes the take asynchronously; recordingFinished() delivers it.
    void stopRecording();
    int64_t recordedFrames() const;

    static QAudioDevice findInputDevice(const QString &deviceId);

signals:
    void outputDeviceChanged();
    void recordingFinished(gb::AudioClipPtr clip);
    void errorOccurred(const QString &message);

private:
    void handleOutputsChanged();
    void startOutputOn(const QAudioDevice &device);
    static QAudioFormat chooseFormat(const QAudioDevice &device, int preferredRate);

    std::shared_ptr<MasterParameters> m_master;
    std::unique_ptr<AudioRenderer> m_renderer;
    QThread m_thread;
    AudioDeviceIO *m_io = nullptr;
    QMediaDevices *m_mediaDevices = nullptr;

    QAudioDevice m_outputDevice;
    QAudioFormat m_format;
    bool m_started = false;

    bool m_inputOpen = false;
    QString m_inputDeviceId;
    int m_inputChannel = -1;
};

} // namespace gb
