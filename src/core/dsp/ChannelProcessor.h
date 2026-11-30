#pragma once

#include "Biquad.h"
#include "ChannelParameters.h"
#include "Dynamics.h"
#include "SmoothedValue.h"

namespace gb::dsp {

/// The DSP state of one channel strip: Noise Gate -> Low Cut -> 3-band EQ ->
/// Compressor -> Fader/Pan. Owned by exactly one renderer and only ever touched
/// from that renderer's thread (after prepare()).
class ChannelProcessor
{
public:
    /// Allocates/initialises everything. Call before the processor is published to a renderer.
    void prepare(double sampleRate);
    void reset();

    /// Runs the insert chain in place according to @p params.
    void processInserts(float *left, float *right, int frames, ChannelParameters &params);

    /// Applies fader gain and balance with smoothing. @p audible = false fades to silence.
    void processFader(float *left, float *right, int frames, const ChannelParameters &params, bool audible);

    /// Combined magnitude response (dB) of low cut + EQ for @p preset at @p frequency.
    static double eqResponseDb(const ChannelPreset &preset, double frequency, double sampleRate);

    static constexpr double kLowShelfHz = 100.0;
    static constexpr double kHighShelfHz = 8000.0;
    static constexpr double kMidQ = 0.9;
    static constexpr double kLowCutQ = 0.707;

private:
    void updateFilters(const ChannelParameters &params);

    double m_sampleRate = 48000.0;
    NoiseGate m_gate;
    Compressor m_compressor;
    Biquad m_lowCut[2];
    Biquad m_lowShelf[2];
    Biquad m_peak[2];
    Biquad m_highShelf[2];

    float m_cachedLow = -1000.0f;
    float m_cachedMid = -1000.0f;
    float m_cachedHigh = -1000.0f;
    float m_cachedMidFreq = -1.0f;
    float m_cachedLowCut = -1.0f;
    bool m_lowCutActive = false;

    SmoothedValue m_gainLeft;
    SmoothedValue m_gainRight;
    bool m_faderInitialised = false;
};

} // namespace gb::dsp
