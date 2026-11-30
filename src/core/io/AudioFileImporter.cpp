#include "AudioFileImporter.h"

#include "WavFile.h"
#include "audio/SampleConversion.h"

#include <QAudioBuffer>
#include <QAudioDecoder>
#include <QFileInfo>
#include <QPointer>
#include <QTimer>
#include <QUrl>

#include <memory>

namespace gb {

AudioFileImporter::AudioFileImporter(QObject *parent)
    : QObject(parent)
{
}

bool AudioFileImporter::isWavFile(const QString &path)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    return suffix == QLatin1String("wav") || suffix == QLatin1String("wave");
}

QStringList AudioFileImporter::supportedNameFilters()
{
    return {QStringLiteral("*.wav"), QStringLiteral("*.wave"), QStringLiteral("*.aif"), QStringLiteral("*.aiff"),
            QStringLiteral("*.mp3"), QStringLiteral("*.m4a"), QStringLiteral("*.aac"), QStringLiteral("*.flac"),
            QStringLiteral("*.caf")};
}

AudioClipPtr AudioFileImporter::makeClip(std::vector<std::vector<float>> channels, int sourceRate,
                                         int targetSampleRate, const QString &clipId, const QString &name)
{
    if (channels.empty() || channels.front().empty())
        return {};
    if (channels.size() > 2)
        channels.resize(2);
    if (sourceRate != targetSampleRate) {
        for (auto &c : channels)
            c = StreamingResampler::resample(c, sourceRate, targetSampleRate);
    }
    return std::make_shared<const AudioClip>(clipId.isEmpty() ? AudioClip::createId() : clipId, name,
                                             targetSampleRate, std::move(channels));
}

AudioClipPtr AudioFileImporter::loadWav(const QString &path, int targetSampleRate, const QString &clipId,
                                        const QString &name, QString *error)
{
    auto data = WavFile::read(path, error);
    if (!data)
        return {};
    auto clip = makeClip(std::move(data->channels), data->sampleRate, targetSampleRate, clipId, name);
    if (!clip && error)
        *error = tr("\"%1\" contains no audio.").arg(QFileInfo(path).fileName());
    return clip;
}

void AudioFileImporter::import(const QString &path, int targetSampleRate, Callback done)
{
    const QString name = QFileInfo(path).completeBaseName();

    if (isWavFile(path)) {
        // Keep the API uniformly asynchronous.
        QTimer::singleShot(0, this, [path, targetSampleRate, name, done = std::move(done)] {
            QString error;
            AudioClipPtr clip = loadWav(path, targetSampleRate, QString(), name, &error);
            done(clip, clip ? QString() : error);
        });
        return;
    }

    struct State
    {
        std::vector<std::vector<float>> channels;
        int sampleRate = 0;
        bool finished = false;
    };
    auto state = std::make_shared<State>();
    auto *decoder = new QAudioDecoder(this);
    auto callback = std::make_shared<Callback>(std::move(done));

    auto finish = [decoder, state, callback, targetSampleRate, name, path](const QString &error) {
        if (state->finished)
            return;
        state->finished = true;
        decoder->deleteLater();
        if (!error.isEmpty()) {
            (*callback)({}, error);
            return;
        }
        AudioClipPtr clip = makeClip(std::move(state->channels), state->sampleRate, targetSampleRate, QString(), name);
        (*callback)(clip, clip ? QString() : tr("\"%1\" contains no audio.").arg(QFileInfo(path).fileName()));
    };

    connect(decoder, &QAudioDecoder::bufferReady, this, [decoder, state] {
        const QAudioBuffer buffer = decoder->read();
        if (!buffer.isValid())
            return;
        const QAudioFormat format = buffer.format();
        if (state->sampleRate == 0)
            state->sampleRate = format.sampleRate();
        SampleConversion::appendDeinterleaved(buffer.constData<char>(), buffer.frameCount(), format, state->channels);
    });
    connect(decoder, &QAudioDecoder::finished, this, [finish] { finish(QString()); });
    connect(decoder, qOverload<QAudioDecoder::Error>(&QAudioDecoder::error), this,
            [finish, decoder, path](QAudioDecoder::Error) {
                finish(tr("Cannot decode \"%1\": %2").arg(QFileInfo(path).fileName(), decoder->errorString()));
            });

    if (!decoder->isSupported()) {
        QTimer::singleShot(0, this, [finish] { finish(tr("Audio decoding is not supported on this system.")); });
        return;
    }
    decoder->setSource(QUrl::fromLocalFile(path));
    decoder->start();
}

} // namespace gb
