#include "AudioEngine.h"

#include "AudioDeviceIO.h"

#include <QLoggingCategory>
#include <QMediaDevices>

namespace gb {

// Debug output is off by default; enable with QT_LOGGING_RULES="gb.*.debug=true".
Q_LOGGING_CATEGORY(lcAudio, "gb.audio", QtInfoMsg)

namespace {
constexpr int kFallbackSampleRate = 48000;
}

AudioEngine::AudioEngine(QObject *parent)
    : QObject(parent)
    , m_master(std::make_shared<MasterParameters>())
    , m_renderer(std::make_unique<AudioRenderer>(m_master))
    , m_mediaDevices(new QMediaDevices(this))
{
    // Decide the project sample rate up-front from the default output device.
    qCDebug(lcAudio) << "Querying the default audio output";
    m_outputDevice = QMediaDevices::defaultAudioOutput();
    qCDebug(lcAudio) << "Default output:" << m_outputDevice.description();
    m_format = chooseFormat(m_outputDevice, 0);
    qCDebug(lcAudio) << "Chosen format:" << m_format;
    m_renderer->prepare(m_format.sampleRate());

    m_thread.setObjectName(QStringLiteral("AudioIO"));
    m_io = new AudioDeviceIO(*m_renderer);
    m_io->moveToThread(&m_thread);
    connect(m_io, &AudioDeviceIO::outputError, this, &AudioEngine::errorOccurred);
    connect(m_io, &AudioDeviceIO::inputError, this, &AudioEngine::errorOccurred);
    m_thread.start(QThread::TimeCriticalPriority);

    connect(m_mediaDevices, &QMediaDevices::audioOutputsChanged, this, &AudioEngine::handleOutputsChanged);
}

AudioEngine::~AudioEngine()
{
    AudioDeviceIO *io = m_io;
    QMetaObject::invokeMethod(io, [io] { io->shutdown(); }, Qt::BlockingQueuedConnection);
    m_thread.quit();
    m_thread.wait();
    delete m_io; // its thread has finished, so deleting from here is safe
    m_io = nullptr;
}

QAudioFormat AudioEngine::chooseFormat(const QAudioDevice &device, int preferredRate)
{
    QAudioFormat format;
    format.setChannelCount(2);
    format.setSampleFormat(QAudioFormat::Float);

    if (device.isNull()) {
        format.setSampleRate(preferredRate > 0 ? preferredRate : kFallbackSampleRate);
        return format;
    }

    int rate = preferredRate > 0 ? preferredRate : device.preferredFormat().sampleRate();
    if (rate <= 0)
        rate = kFallbackSampleRate;
    format.setSampleRate(rate);
    if (device.isFormatSupported(format))
        return format;

    format.setSampleFormat(QAudioFormat::Int16);
    if (device.isFormatSupported(format))
        return format;

    QAudioFormat preferred = device.preferredFormat();
    if (preferredRate > 0 && preferred.sampleRate() != preferredRate)
        qCWarning(lcAudio) << "Output device does not support" << preferredRate << "Hz; playback pitch may be off";
    return preferred;
}

bool AudioEngine::start()
{
    if (m_started)
        return isOutputAvailable();
    m_started = true;
    if (m_outputDevice.isNull()) {
        emit errorOccurred(tr("No audio output device found. Playback is disabled."));
        return false;
    }
    startOutputOn(m_outputDevice);
    return true;
}

void AudioEngine::startOutputOn(const QAudioDevice &device)
{
    const QAudioFormat format = m_format;
    AudioDeviceIO *io = m_io;
    QMetaObject::invokeMethod(io, [io, device, format] { io->startOutput(device, format); }, Qt::QueuedConnection);
    qCInfo(lcAudio) << "Audio output:" << device.description() << format.sampleRate() << "Hz"
                    << format.channelCount() << "ch" << format.sampleFormat();
}

void AudioEngine::handleOutputsChanged()
{
    if (!m_started)
        return;
    const QAudioDevice newDefault = QMediaDevices::defaultAudioOutput();
    if (newDefault == m_outputDevice)
        return;

    m_outputDevice = newDefault;
    if (newDefault.isNull()) {
        AudioDeviceIO *io = m_io;
        QMetaObject::invokeMethod(io, [io] { io->stopOutput(); }, Qt::QueuedConnection);
    } else {
        // Keep the project sample rate; only the sample format may change.
        m_format = chooseFormat(newDefault, m_format.sampleRate());
        if (m_format.sampleRate() != static_cast<int>(m_renderer->sampleRate()))
            emit errorOccurred(tr("The new output device runs at a different sample rate; "
                                  "please restart Thomis GaragenBand for correct playback speed."));
        startOutputOn(newDefault);
    }
    emit outputDeviceChanged();
}

QAudioDevice AudioEngine::findInputDevice(const QString &deviceId)
{
    if (!deviceId.isEmpty()) {
        const QByteArray id = deviceId.toUtf8();
        const auto inputs = QMediaDevices::audioInputs();
        for (const QAudioDevice &d : inputs) {
            if (d.id() == id)
                return d;
        }
    }
    return QMediaDevices::defaultAudioInput();
}

void AudioEngine::openInput(const QString &deviceId, int channel)
{
    if (m_inputOpen && deviceId == m_inputDeviceId && channel == m_inputChannel)
        return;

    const QAudioDevice device = findInputDevice(deviceId);
    if (device.isNull()) {
        closeInput();
        emit errorOccurred(tr("No audio input device found."));
        return;
    }

    m_inputOpen = true;
    m_inputDeviceId = deviceId;
    m_inputChannel = channel;
    const double rate = m_renderer->sampleRate();
    AudioDeviceIO *io = m_io;
    QMetaObject::invokeMethod(io, [io, device, channel, rate] { io->openInput(device, channel, rate); },
                              Qt::QueuedConnection);
}

void AudioEngine::closeInput()
{
    if (!m_inputOpen)
        return;
    m_inputOpen = false;
    m_inputDeviceId.clear();
    m_inputChannel = -1;
    AudioDeviceIO *io = m_io;
    QMetaObject::invokeMethod(io, [io] { io->closeInput(); }, Qt::QueuedConnection);
}

void AudioEngine::setInputGain(float gain)
{
    m_io->setInputGain(gain);
}

void AudioEngine::startRecording(int64_t recordStart, bool waitForPosition)
{
    AudioDeviceIO *io = m_io;
    QMetaObject::invokeMethod(io, [io, recordStart, waitForPosition] { io->startRecording(recordStart, waitForPosition); },
                              Qt::QueuedConnection);
}

void AudioEngine::stopRecording()
{
    AudioDeviceIO *io = m_io;
    const int rate = static_cast<int>(m_renderer->sampleRate());
    QMetaObject::invokeMethod(
        io,
        [this, io, rate] {
            std::vector<float> samples = io->stopRecording();
            // Hand the take back to the GUI thread.
            QMetaObject::invokeMethod(
                this,
                [this, rate, samples = std::move(samples)]() mutable {
                    if (samples.empty()) {
                        emit recordingFinished({});
                        return;
                    }
                    std::vector<std::vector<float>> channels;
                    channels.push_back(std::move(samples));
                    auto clip = std::make_shared<const AudioClip>(AudioClip::createId(), tr("Recording"), rate,
                                                                  std::move(channels));
                    emit recordingFinished(clip);
                },
                Qt::QueuedConnection);
        },
        Qt::QueuedConnection);
}

int64_t AudioEngine::recordedFrames() const
{
    return m_io->recordedFrames();
}

} // namespace gb
