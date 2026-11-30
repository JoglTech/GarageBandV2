#pragma once

#include "ChannelPreset.h"

#include <atomic>

namespace gb {

/// Lock-free parameter block shared between the GUI thread (writer of settings,
/// reader of meters) and the audio thread (reader of settings, writer of meters).
struct ChannelParameters
{
    // Mixer
    std::atomic<float> gain{1.0f};
    std::atomic<float> pan{0.0f};
    std::atomic<bool> muted{false};
    std::atomic<bool> solo{false};
    std::atomic<bool> monitoring{false};

    // Inserts
    std::atomic<bool> gateEnabled{false};
    std::atomic<float> gateThresholdDb{-60.0f};
    std::atomic<bool> compressorEnabled{true};
    std::atomic<float> compressorAmount{0.25f};
    std::atomic<bool> eqEnabled{true};
    std::atomic<float> eqLowDb{0.0f};
    std::atomic<float> eqMidDb{0.0f};
    std::atomic<float> eqHighDb{0.0f};
    std::atomic<float> eqMidFrequency{1000.0f};
    std::atomic<float> lowCutFrequency{ChannelPreset::kLowCutOffHz};

    // Sends
    std::atomic<float> ambienceSend{0.15f};
    std::atomic<float> reverbSend{0.10f};

    // Meters (written by the audio thread)
    std::atomic<float> peakLeft{0.0f};
    std::atomic<float> peakRight{0.0f};
    std::atomic<float> gainReductionDb{0.0f};

    void applyPreset(const ChannelPreset &p)
    {
        gateEnabled = p.gateEnabled;
        gateThresholdDb = p.gateThresholdDb;
        compressorEnabled = p.compressorEnabled;
        compressorAmount = p.compressorAmount;
        eqEnabled = p.eqEnabled;
        eqLowDb = p.eqLowDb;
        eqMidDb = p.eqMidDb;
        eqHighDb = p.eqHighDb;
        eqMidFrequency = p.eqMidFrequency;
        lowCutFrequency = p.lowCutFrequency;
        ambienceSend = p.ambienceSend;
        reverbSend = p.reverbSend;
    }
};

/// Master bus parameters.
struct MasterParameters
{
    std::atomic<float> gain{1.0f};
    std::atomic<float> ambienceReturn{0.8f};
    std::atomic<float> reverbReturn{0.8f};
    std::atomic<float> metronomeLevel{0.6f};

    std::atomic<float> peakLeft{0.0f};
    std::atomic<float> peakRight{0.0f};
};

/// Stores @p value into @p peak if it is larger (single writer: the audio thread).
inline void updatePeak(std::atomic<float> &peak, float value)
{
    if (value > peak.load(std::memory_order_relaxed))
        peak.store(value, std::memory_order_relaxed);
}

} // namespace gb
