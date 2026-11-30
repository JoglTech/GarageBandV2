#include "SampleConversion.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace gb {

namespace SampleConversion {

float readSample(const char *ptr, QAudioFormat::SampleFormat format)
{
    switch (format) {
    case QAudioFormat::UInt8: {
        uint8_t v;
        std::memcpy(&v, ptr, 1);
        return (static_cast<float>(v) - 128.0f) / 128.0f;
    }
    case QAudioFormat::Int16: {
        int16_t v;
        std::memcpy(&v, ptr, 2);
        return static_cast<float>(v) / 32768.0f;
    }
    case QAudioFormat::Int32: {
        int32_t v;
        std::memcpy(&v, ptr, 4);
        return static_cast<float>(static_cast<double>(v) / 2147483648.0);
    }
    case QAudioFormat::Float: {
        float v;
        std::memcpy(&v, ptr, 4);
        return std::isfinite(v) ? v : 0.0f;
    }
    default:
        return 0.0f;
    }
}

void extractChannel(const char *data, int64_t frames, const QAudioFormat &format, int channel, float *out)
{
    const int channels = std::max(1, format.channelCount());
    const int bytesPerSample = format.bytesPerSample();
    const int bytesPerFrame = bytesPerSample * channels;
    channel = std::clamp(channel, 0, channels - 1);
    const auto sampleFormat = format.sampleFormat();
    for (int64_t i = 0; i < frames; ++i)
        out[i] = readSample(data + i * bytesPerFrame + channel * bytesPerSample, sampleFormat);
}

void appendDeinterleaved(const char *data, int64_t frames, const QAudioFormat &format,
                         std::vector<std::vector<float>> &out)
{
    const int channels = std::max(1, format.channelCount());
    const int bytesPerSample = format.bytesPerSample();
    const int bytesPerFrame = bytesPerSample * channels;
    if (static_cast<int>(out.size()) != channels)
        out.resize(static_cast<size_t>(channels));
    const auto sampleFormat = format.sampleFormat();
    for (int c = 0; c < channels; ++c) {
        auto &dst = out[static_cast<size_t>(c)];
        const size_t base = dst.size();
        dst.resize(base + static_cast<size_t>(frames));
        for (int64_t i = 0; i < frames; ++i)
            dst[base + static_cast<size_t>(i)] = readSample(data + i * bytesPerFrame + c * bytesPerSample,
                                                            sampleFormat);
    }
}

namespace {
void writeSample(char *ptr, float value, QAudioFormat::SampleFormat format)
{
    value = std::clamp(value, -1.0f, 1.0f);
    switch (format) {
    case QAudioFormat::UInt8: {
        const auto v = static_cast<uint8_t>(std::lround(value * 127.0f) + 128);
        std::memcpy(ptr, &v, 1);
        break;
    }
    case QAudioFormat::Int16: {
        const auto v = static_cast<int16_t>(std::lround(value * 32767.0f));
        std::memcpy(ptr, &v, 2);
        break;
    }
    case QAudioFormat::Int32: {
        const auto v = static_cast<int32_t>(std::llround(static_cast<double>(value) * 2147483647.0));
        std::memcpy(ptr, &v, 4);
        break;
    }
    case QAudioFormat::Float:
        std::memcpy(ptr, &value, 4);
        break;
    default:
        break;
    }
}
} // namespace

void writeInterleaved(const float *left, const float *right, int frames, const QAudioFormat &format, char *out)
{
    const int channels = std::max(1, format.channelCount());
    const int bytesPerSample = format.bytesPerSample();
    const int bytesPerFrame = bytesPerSample * channels;
    const auto sampleFormat = format.sampleFormat();
    for (int i = 0; i < frames; ++i) {
        char *frame = out + static_cast<ptrdiff_t>(i) * bytesPerFrame;
        if (channels == 1) {
            writeSample(frame, 0.5f * (left[i] + right[i]), sampleFormat);
            continue;
        }
        writeSample(frame, left[i], sampleFormat);
        writeSample(frame + bytesPerSample, right[i], sampleFormat);
        for (int c = 2; c < channels; ++c)
            writeSample(frame + c * bytesPerSample, 0.0f, sampleFormat);
    }
}

} // namespace SampleConversion

// ---------------------------------------------------------------- StreamingResampler

void StreamingResampler::setRates(double inputRate, double outputRate)
{
    m_step = (inputRate > 0.0 && outputRate > 0.0) ? inputRate / outputRate : 1.0;
    reset();
}

void StreamingResampler::reset()
{
    m_position = 0.0;
    m_history.assign(1, 0.0f); // one sample of history before the first input sample
}

void StreamingResampler::process(const float *input, size_t count, std::vector<float> &output)
{
    if (isPassThrough()) {
        output.insert(output.end(), input, input + count);
        return;
    }

    m_history.insert(m_history.end(), input, input + count);

    // Output sample k sits at input time m_position (relative to m_history[1]).
    // Hermite interpolation needs history[i] .. history[i + 3].
    while (true) {
        const auto i = static_cast<size_t>(m_position);
        if (i + 3 >= m_history.size())
            break;
        const auto f = static_cast<float>(m_position - static_cast<double>(i));
        const float y0 = m_history[i];
        const float y1 = m_history[i + 1];
        const float y2 = m_history[i + 2];
        const float y3 = m_history[i + 3];
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        output.push_back(((c3 * f + c2) * f + c1) * f + y1);
        m_position += m_step;
    }

    const auto consumed = static_cast<size_t>(m_position);
    if (consumed > 0) {
        const size_t drop = std::min(consumed, m_history.size());
        m_history.erase(m_history.begin(), m_history.begin() + static_cast<std::ptrdiff_t>(drop));
        m_position -= static_cast<double>(drop);
    }
}

void StreamingResampler::flush(std::vector<float> &output)
{
    if (isPassThrough())
        return;
    const float zeros[3] = {0.0f, 0.0f, 0.0f};
    process(zeros, 3, output);
}

std::vector<float> StreamingResampler::resample(const std::vector<float> &input, double inputRate,
                                                double outputRate)
{
    if (inputRate <= 0.0 || outputRate <= 0.0 || inputRate == outputRate)
        return input;

    StreamingResampler r(inputRate, outputRate);
    std::vector<float> out;
    const auto expected = static_cast<size_t>(std::ceil(static_cast<double>(input.size()) * outputRate / inputRate));
    out.reserve(expected + 4);
    r.process(input.data(), input.size(), out);
    r.flush(out);
    out.resize(expected, 0.0f);
    return out;
}

} // namespace gb
