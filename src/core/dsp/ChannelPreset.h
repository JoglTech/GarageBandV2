#pragma once

namespace gb {

/// Value object describing the insert/send settings of a channel strip.
/// Used for patches (library presets), serialisation and undo.
struct ChannelPreset
{
    static constexpr float kLowCutOffHz = 20.0f;
    static constexpr float kLowCutMaxHz = 500.0f;
    static constexpr float kMidFreqMinHz = 200.0f;
    static constexpr float kMidFreqMaxHz = 8000.0f;
    static constexpr float kEqRangeDb = 12.0f;
    static constexpr float kGateMinDb = -80.0f;
    static constexpr float kGateMaxDb = -20.0f;

    bool gateEnabled = false;
    float gateThresholdDb = -60.0f;

    bool compressorEnabled = true;
    float compressorAmount = 0.25f; ///< 0..1

    bool eqEnabled = true;
    float eqLowDb = 0.0f;
    float eqMidDb = 0.0f;
    float eqHighDb = 0.0f;
    float eqMidFrequency = 1000.0f;
    float lowCutFrequency = kLowCutOffHz; ///< <= kLowCutOffHz means "off"

    float ambienceSend = 0.15f; ///< 0..1
    float reverbSend = 0.10f;   ///< 0..1

    bool operator==(const ChannelPreset &) const = default;
};

} // namespace gb
