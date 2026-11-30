#include "AudioDeviceIO.h"

#include "AudioOutputStream.h"
#include "AudioRenderer.h"

#include <QAudioSink>
#include <QAudioSource>

#include <algorithm>

namespace gb {

AudioDeviceIO::AudioDeviceIO(AudioRenderer &renderer, QObject *parent)
    : QObject(parent)
    , m_renderer(renderer)
{
}

AudioDeviceIO::~AudioDeviceIO()
{
    shutdown();
}

void AudioDeviceIO::startOutput(const QAudioDevice &device, const QAudioFormat &format)
{
    stopOutput();

    m_outputStream = new AudioOutputStream(m_renderer, format, this);
    m_outputStream->open(QIODevice::ReadOnly);

    m_sink = new QAudioSink(device, format, this);
    // ~30 ms of device buffering: low enough for responsive transport, high enough
    // to survive GUI hiccups.
    m_sink->setBufferSize(format.bytesForDuration(30000));
    m_sink->start(m_outputStream);

    if (m_sink->error() != QAudio::NoError) {
        emit outputError(tr("Could not start audio output on \"%1\".").arg(device.description()));
        stopOutput();
    }
}

void AudioDeviceIO::stopOutput()
{
    if (m_sink) {
        m_sink->stop();
        delete m_sink;
        m_sink = nullptr;
    }
    if (m_outputStream) {
        m_outputStream->close();
        delete m_outputStream;
        m_outputStream = nullptr;
    }
}

void AudioDeviceIO::openInput(const QAudioDevice &device, int channel, double projectSampleRate)
{
    closeInput();
    if (device.isNull()) {
        emit inputError(tr("No audio input device available."));
        return;
    }

    QAudioFormat format = device.preferredFormat();
    const int wantedChannels = std::clamp(std::max(format.channelCount(), channel + 1), 1,
                                          std::max(1, device.maximumChannelCount()));
    QAudioFormat floatFormat = format;
    floatFormat.setSampleFormat(QAudioFormat::Float);
    floatFormat.setChannelCount(wantedChannels);
    if (device.isFormatSupported(floatFormat))
        format = floatFormat;

    m_inputFormat = format;
    m_inputChannel = std::clamp(channel, 0, std::max(0, format.channelCount() - 1));
    m_pendingBytes.clear();
    m_resampler.setRates(format.sampleRate(), projectSampleRate);

    m_source = new QAudioSource(device, format, this);
    m_source->setBufferSize(format.bytesForDuration(20000));
    m_inputDevice = m_source->start();
    if (!m_inputDevice || m_source->error() != QAudio::NoError) {
        emit inputError(tr("Could not open audio input \"%1\".").arg(device.description()));
        closeInput();
        return;
    }
    connect(m_inputDevice, &QIODevice::readyRead, this, &AudioDeviceIO::onInputReady);
}

void AudioDeviceIO::closeInput()
{
    if (m_recording)
        stopRecording();
    if (m_source) {
        if (m_inputDevice)
            disconnect(m_inputDevice, nullptr, this, nullptr);
        m_source->stop();
        delete m_source;
        m_source = nullptr;
        m_inputDevice = nullptr;
    }
    m_pendingBytes.clear();
}

void AudioDeviceIO::startRecording(int64_t recordStart, bool waitForPosition)
{
    // Throw away anything captured before the user pressed record.
    if (m_inputDevice)
        m_inputDevice->readAll();
    m_pendingBytes.clear();

    m_recorded.clear();
    m_recorded.reserve(static_cast<size_t>(m_renderer.sampleRate() * 60.0));
    m_recordStart = recordStart;
    m_waitForPosition = waitForPosition;
    m_recording = true;
    m_recordedFrames.store(0);

    if (!m_source)
        emit inputError(tr("No audio input is open; nothing will be recorded."));
}

std::vector<float> AudioDeviceIO::stopRecording()
{
    if (m_recording && m_inputDevice)
        onInputReady(); // collect what is still buffered
    m_recording = false;
    std::vector<float> result = std::move(m_recorded);
    m_recorded = {};
    m_recordedFrames.store(0);
    return result;
}

void AudioDeviceIO::shutdown()
{
    closeInput();
    stopOutput();
}

void AudioDeviceIO::onInputReady()
{
    if (!m_inputDevice)
        return;

    m_pendingBytes.append(m_inputDevice->readAll());
    const int bytesPerFrame = m_inputFormat.bytesPerFrame();
    if (bytesPerFrame <= 0)
        return;
    const qsizetype frames = m_pendingBytes.size() / bytesPerFrame;
    if (frames <= 0)
        return;

    m_converted.resize(static_cast<size_t>(frames));
    SampleConversion::extractChannel(m_pendingBytes.constData(), frames, m_inputFormat, m_inputChannel,
                                     m_converted.data());
    m_pendingBytes.remove(0, frames * bytesPerFrame);

    const float gain = m_inputGain.load();
    for (float &s : m_converted)
        s *= gain;

    m_resampled.clear();
    m_resampler.process(m_converted.data(), m_converted.size(), m_resampled);
    if (m_resampled.empty())
        return;

    // Live monitoring
    m_renderer.inputBuffer().write(m_resampled.data(), m_resampled.size());

    if (!m_recording)
        return;

    size_t first = 0;
    if (m_waitForPosition) {
        const int64_t position = m_renderer.position();
        if (position < m_recordStart)
            return; // still counting in
        // Keep only the part of this chunk that belongs after the record start.
        const auto late = static_cast<size_t>(std::min<int64_t>(position - m_recordStart,
                                                                 static_cast<int64_t>(m_resampled.size())));
        first = m_resampled.size() - late;
        m_waitForPosition = false;
    }
    m_recorded.insert(m_recorded.end(), m_resampled.begin() + static_cast<std::ptrdiff_t>(first),
                      m_resampled.end());
    m_recordedFrames.store(static_cast<int64_t>(m_recorded.size()));
}

} // namespace gb
