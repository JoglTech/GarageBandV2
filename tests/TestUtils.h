#pragma once

#include "model/AudioClip.h"
#include "model/AudioRegion.h"

#include <cmath>
#include <numbers>
#include <vector>

namespace gb::test {

/// Mono clip filled with a constant value (easy to verify after mixing).
inline AudioClipPtr constantClip(int64_t frames, float value, int sampleRate = 48000)
{
    std::vector<std::vector<float>> channels(1, std::vector<float>(static_cast<size_t>(frames), value));
    return std::make_shared<const AudioClip>(AudioClip::createId(), QStringLiteral("const"), sampleRate,
                                             std::move(channels));
}

/// Mono clip with a ramp 0, 1, 2, ... (sample index encoded in the value).
inline AudioClipPtr rampClip(int64_t frames, int sampleRate = 48000)
{
    std::vector<float> data(static_cast<size_t>(frames));
    for (size_t i = 0; i < data.size(); ++i)
        data[i] = static_cast<float>(i);
    std::vector<std::vector<float>> channels{std::move(data)};
    return std::make_shared<const AudioClip>(AudioClip::createId(), QStringLiteral("ramp"), sampleRate,
                                             std::move(channels));
}

/// Stereo sine clip.
inline AudioClipPtr sineClip(int64_t frames, double hz, float amplitude, int sampleRate = 48000)
{
    std::vector<std::vector<float>> channels(2, std::vector<float>(static_cast<size_t>(frames)));
    for (int64_t i = 0; i < frames; ++i) {
        const auto v = static_cast<float>(amplitude * std::sin(2.0 * std::numbers::pi * hz * i / sampleRate));
        channels[0][static_cast<size_t>(i)] = v;
        channels[1][static_cast<size_t>(i)] = v;
    }
    return std::make_shared<const AudioClip>(AudioClip::createId(), QStringLiteral("sine"), sampleRate,
                                             std::move(channels));
}

inline AudioRegion makeRegion(const AudioClipPtr &clip, int64_t start, int64_t offset = 0, int64_t length = -1)
{
    AudioRegion r;
    r.id = AudioRegion::createId();
    r.name = clip->name();
    r.clip = clip;
    r.start = start;
    r.offset = offset;
    r.length = length < 0 ? clip->frameCount() - offset : length;
    return r;
}

} // namespace gb::test
