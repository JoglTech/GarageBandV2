#pragma once

#include <QString>

#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

namespace gb {

/// Minimal, dependency-free RIFF/WAVE reader and writer.
///
/// Reading supports PCM 8/16/24/32 bit, IEEE float 32/64 bit and WAVE_FORMAT_EXTENSIBLE.
/// Writing produces 32-bit float (lossless for the engine) or 16/24-bit PCM (for export).
namespace WavFile {

struct Data
{
    int sampleRate = 0;
    std::vector<std::vector<float>> channels; ///< planar
};

enum class SampleFormat { Float32, Pcm16, Pcm24 };

std::optional<Data> read(const QString &path, QString *error = nullptr);

/// Writes planar channels. @p progress (0..1) is optional.
bool write(const QString &path, int sampleRate, const std::vector<std::vector<float>> &channels,
           SampleFormat format, QString *error = nullptr);

/// Streaming writer for long renders.
class Writer
{
public:
    Writer() = default;
    ~Writer();
    Writer(const Writer &) = delete;
    Writer &operator=(const Writer &) = delete;

    bool open(const QString &path, int sampleRate, int channels, SampleFormat format, QString *error = nullptr);
    /// Appends @p frames frames of planar data (one pointer per channel).
    bool writeFrames(const float *const *channels, int64_t frames);
    bool close(QString *error = nullptr);
    bool isOpen() const;

private:
    struct Impl;
    Impl *d = nullptr;
};

} // namespace WavFile
} // namespace gb
