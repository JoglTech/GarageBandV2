#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>

namespace gb::dsp {

inline constexpr double kPi = std::numbers::pi;
inline constexpr float kSilenceDb = -120.0f;

inline float dbToGain(float db)
{
    return db <= kSilenceDb ? 0.0f : std::pow(10.0f, db / 20.0f);
}

inline float gainToDb(float gain)
{
    return gain <= 1.0e-6f ? kSilenceDb : 20.0f * std::log10(gain);
}

/// GarageBand-like fader law: position 0..1 maps to -inf..+6 dB (gain = 2 * pos^3).
/// Unity gain sits at position ~0.794.
namespace Fader {
inline float positionToGain(float position)
{
    position = std::clamp(position, 0.0f, 1.0f);
    return 2.0f * position * position * position;
}
inline float gainToPosition(float gain)
{
    return std::clamp(std::cbrt(std::max(gain, 0.0f) / 2.0f), 0.0f, 1.0f);
}
inline float unityPosition()
{
    return gainToPosition(1.0f);
}
} // namespace Fader

/// Maps a normalised 0..1 knob to a logarithmic frequency range.
inline float normToLogFrequency(float norm, float minHz, float maxHz)
{
    norm = std::clamp(norm, 0.0f, 1.0f);
    return minHz * std::pow(maxHz / minHz, norm);
}

inline float logFrequencyToNorm(float hz, float minHz, float maxHz)
{
    hz = std::clamp(hz, minHz, maxHz);
    return std::log(hz / minHz) / std::log(maxHz / minHz);
}

/// Flushes values that would otherwise become denormals in feedback loops.
inline float flushDenormal(float v)
{
    return std::abs(v) < 1.0e-15f ? 0.0f : v;
}

} // namespace gb::dsp
