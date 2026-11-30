#pragma once

#include "model/AudioClip.h"

#include <QObject>
#include <QString>

#include <functional>
#include <vector>

namespace gb {

/// Loads audio files into AudioClips at the project sample rate.
/// WAV files are read with the built-in reader; everything else (mp3, m4a/aac,
/// aiff, flac, ... depending on the platform) goes through QAudioDecoder.
class AudioFileImporter : public QObject
{
    Q_OBJECT

public:
    using Callback = std::function<void(AudioClipPtr clip, const QString &error)>;

    explicit AudioFileImporter(QObject *parent = nullptr);

    /// Imports @p path asynchronously; @p done is always invoked exactly once (on this thread).
    void import(const QString &path, int targetSampleRate, Callback done);

    /// Synchronous WAV loading (used for project media).
    static AudioClipPtr loadWav(const QString &path, int targetSampleRate, const QString &clipId,
                                const QString &name, QString *error);

    /// Builds a clip from planar data, resampling to @p targetSampleRate and keeping at most two channels.
    static AudioClipPtr makeClip(std::vector<std::vector<float>> channels, int sourceRate, int targetSampleRate,
                                 const QString &clipId, const QString &name);

    static bool isWavFile(const QString &path);
    static QStringList supportedNameFilters();
};

} // namespace gb
