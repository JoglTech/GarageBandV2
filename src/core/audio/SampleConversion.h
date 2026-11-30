#pragma once

#include <QAudioFormat>

#include <cstdint>
#include <vector>

namespace gb {

/// Conversions between Qt's interleaved device formats and planar float buffers.
namespace SampleConversion {

/// Reads one sample of @p format at @p ptr as float in [-1, 1].
float readSample(const char *ptr, QAudioFormat::SampleFormat format);

/// Extracts channel @p channel (clamped) of @p frames interleaved frames.
void extractChannel(const char *data, int64_t frames, const QAudioFormat &format, int channel, float *out);

/// Appends @p frames interleaved frames to the planar buffers in @p out
/// (out is resized to the format's channel count if necessary).
void appendDeinterleaved(const char *data, int64_t frames, const QAudioFormat &format,
                         std::vector<std::vector<float>> &out);

/// Writes planar stereo to an interleaved device buffer. Extra device channels are
/// silenced; a mono device receives (L+R)/2.
void writeInterleaved(const float *left, const float *right, int frames, const QAudioFormat &format, char *out);

} // namespace SampleConversion

/// Streaming 4-point Hermite resampler (mono). Works on arbitrarily sized chunks
/// and keeps the interpolation history between calls.
class StreamingResampler
{
public:
    StreamingResampler() = default;
    StreamingResampler(double inputRate, double outputRate) { setRates(inputRate, outputRate); }

    void setRates(double inputRate, double outputRate);
    void reset();
    bool isPassThrough() const { return m_step == 1.0; }

    /// Appends the resampled version of @p input to @p output.
    void process(const float *input, size_t count, std::vector<float> &output);

    /// Flushes the remaining history (call once at the end of a finite stream).
    void flush(std::vector<float> &output);

    /// Resamples a whole buffer in one go.
    static std::vector<float> resample(const std::vector<float> &input, double inputRate, double outputRate);

private:
    double m_step = 1.0; ///< input samples per output sample
    double m_position = 0.0;
    std::vector<float> m_history;
};

} // namespace gb
