#pragma once

#include "SampleConversion.h"

#include <QAudioDevice>
#include <QAudioFormat>
#include <QByteArray>
#include <QObject>

#include <atomic>
#include <cstdint>
#include <vector>

QT_BEGIN_NAMESPACE
class QAudioSink;
class QAudioSource;
class QIODevice;
QT_END_NAMESPACE

namespace gb {

class AudioOutputStream;
class AudioRenderer;

/// Owns the Qt audio devices. Lives in (and must only be used from) the dedicated
/// audio I/O thread; AudioEngine forwards calls to it with queued invocations.
class AudioDeviceIO : public QObject
{
    Q_OBJECT

public:
    explicit AudioDeviceIO(AudioRenderer &renderer, QObject *parent = nullptr);
    ~AudioDeviceIO() override;

    void startOutput(const QAudioDevice &device, const QAudioFormat &format);
    void stopOutput();

    void openInput(const QAudioDevice &device, int channel, double projectSampleRate);
    void closeInput();

    /// @p waitForPosition: drop input until the renderer reaches @p recordStart (count-in).
    void startRecording(int64_t recordStart, bool waitForPosition);
    std::vector<float> stopRecording();

    void shutdown();

    // Thread-safe accessors
    void setInputGain(float gain) { m_inputGain.store(gain); }
    int64_t recordedFrames() const { return m_recordedFrames.load(); }

signals:
    void outputError(const QString &message);
    void inputError(const QString &message);

private:
    void onInputReady();

    AudioRenderer &m_renderer;

    QAudioSink *m_sink = nullptr;
    AudioOutputStream *m_outputStream = nullptr;

    QAudioSource *m_source = nullptr;
    QIODevice *m_inputDevice = nullptr;
    QAudioFormat m_inputFormat;
    int m_inputChannel = 0;
    QByteArray m_pendingBytes;
    std::vector<float> m_converted;
    std::vector<float> m_resampled;
    StreamingResampler m_resampler;

    bool m_recording = false;
    bool m_waitForPosition = false;
    int64_t m_recordStart = 0;
    std::vector<float> m_recorded;

    std::atomic<float> m_inputGain{1.0f};
    std::atomic<int64_t> m_recordedFrames{0};
};

} // namespace gb
