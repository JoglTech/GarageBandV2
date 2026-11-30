#pragma once

#include "AudioEncoder.h"

#include <memory>

namespace gb {

/// Compressed / lossless formats via FFmpeg (libavcodec + libavformat + libswresample).
/// Only compiled when GB_HAVE_FFMPEG is defined.
class FfmpegEncoder : public AudioEncoder
{
public:
    struct Config
    {
        const char *codec = nullptr;     ///< libavcodec encoder name, e.g. "libmp3lame"
        const char *container = nullptr; ///< libavformat muxer name, e.g. "mp3"
        int bitRate = 0;                 ///< bits per second for lossy codecs (0 = codec default)
        int bitsPerSample = 0;           ///< 16 or 24 for lossless codecs (0 = not applicable)
    };

    explicit FfmpegEncoder(const Config &config);
    ~FfmpegEncoder() override;

    bool open(const QString &path, int sampleRate, int channels, QString *error) override;
    bool write(const float *const *channels, int frames, QString *error) override;
    bool finish(QString *error) override;
    void abort() override;

    /// True if libavcodec in this build provides encoder @p codecName.
    static bool isEncoderAvailable(const char *codecName);

private:
    struct Impl;
    std::unique_ptr<Impl> d;
};

} // namespace gb
