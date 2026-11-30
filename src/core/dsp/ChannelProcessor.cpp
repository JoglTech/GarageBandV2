#include "ChannelProcessor.h"

#include "DspMath.h"

#include <algorithm>

namespace gb::dsp {

void ChannelProcessor::prepare(double sampleRate)
{
    m_sampleRate = sampleRate;
    m_gate.prepare(sampleRate);
    m_compressor.prepare(sampleRate);
    m_gainLeft.prepare(sampleRate);
    m_gainRight.prepare(sampleRate);
    m_cachedLow = m_cachedMid = m_cachedHigh = -1000.0f;
    m_cachedMidFreq = m_cachedLowCut = -1.0f;
    m_faderInitialised = false;
    reset();
}

void ChannelProcessor::reset()
{
    m_gate.reset();
    m_compressor.reset();
    for (int c = 0; c < 2; ++c) {
        m_lowCut[c].reset();
        m_lowShelf[c].reset();
        m_peak[c].reset();
        m_highShelf[c].reset();
    }
}

void ChannelProcessor::updateFilters(const ChannelParameters &params)
{
    const float low = params.eqLowDb.load(std::memory_order_relaxed);
    const float mid = params.eqMidDb.load(std::memory_order_relaxed);
    const float high = params.eqHighDb.load(std::memory_order_relaxed);
    const float midFreq = params.eqMidFrequency.load(std::memory_order_relaxed);
    const float lowCut = params.lowCutFrequency.load(std::memory_order_relaxed);

    if (low != m_cachedLow) {
        m_cachedLow = low;
        const auto c = BiquadCoefficients::lowShelf(m_sampleRate, kLowShelfHz, low);
        m_lowShelf[0].setCoefficients(c);
        m_lowShelf[1].setCoefficients(c);
    }
    if (mid != m_cachedMid || midFreq != m_cachedMidFreq) {
        m_cachedMid = mid;
        m_cachedMidFreq = midFreq;
        const auto c = BiquadCoefficients::peaking(m_sampleRate, midFreq, kMidQ, mid);
        m_peak[0].setCoefficients(c);
        m_peak[1].setCoefficients(c);
    }
    if (high != m_cachedHigh) {
        m_cachedHigh = high;
        const auto c = BiquadCoefficients::highShelf(m_sampleRate, kHighShelfHz, high);
        m_highShelf[0].setCoefficients(c);
        m_highShelf[1].setCoefficients(c);
    }
    if (lowCut != m_cachedLowCut) {
        m_cachedLowCut = lowCut;
        const bool active = lowCut > ChannelPreset::kLowCutOffHz;
        if (active && !m_lowCutActive) {
            m_lowCut[0].reset();
            m_lowCut[1].reset();
        }
        m_lowCutActive = active;
        if (active) {
            const auto c = BiquadCoefficients::highPass(m_sampleRate, lowCut, kLowCutQ);
            m_lowCut[0].setCoefficients(c);
            m_lowCut[1].setCoefficients(c);
        }
    }
}

void ChannelProcessor::processInserts(float *left, float *right, int frames, ChannelParameters &params)
{
    if (params.gateEnabled.load(std::memory_order_relaxed)) {
        m_gate.setThresholdDb(params.gateThresholdDb.load(std::memory_order_relaxed));
        m_gate.process(left, right, frames);
    }

    if (params.eqEnabled.load(std::memory_order_relaxed)) {
        updateFilters(params);
        for (int i = 0; i < frames; ++i) {
            float l = left[i];
            float r = right[i];
            if (m_lowCutActive) {
                l = m_lowCut[0].process(l);
                r = m_lowCut[1].process(r);
            }
            l = m_highShelf[0].process(m_peak[0].process(m_lowShelf[0].process(l)));
            r = m_highShelf[1].process(m_peak[1].process(m_lowShelf[1].process(r)));
            left[i] = l;
            right[i] = r;
        }
    }

    if (params.compressorEnabled.load(std::memory_order_relaxed)) {
        m_compressor.setAmount(params.compressorAmount.load(std::memory_order_relaxed));
        m_compressor.process(left, right, frames);
        params.gainReductionDb.store(m_compressor.gainReductionDb(), std::memory_order_relaxed);
    } else {
        params.gainReductionDb.store(0.0f, std::memory_order_relaxed);
    }
}

void ChannelProcessor::processFader(float *left, float *right, int frames, const ChannelParameters &params,
                                    bool audible)
{
    float gain = audible ? params.gain.load(std::memory_order_relaxed) : 0.0f;
    const float pan = std::clamp(params.pan.load(std::memory_order_relaxed), -1.0f, 1.0f);

    // Balance law: centre is unity on both sides.
    const float targetLeft = gain * (pan <= 0.0f ? 1.0f : 1.0f - pan);
    const float targetRight = gain * (pan >= 0.0f ? 1.0f : 1.0f + pan);
    m_gainLeft.setTarget(targetLeft);
    m_gainRight.setTarget(targetRight);
    if (!m_faderInitialised) {
        m_gainLeft.snapToTarget();
        m_gainRight.snapToTarget();
        m_faderInitialised = true;
    }

    for (int i = 0; i < frames; ++i) {
        left[i] *= m_gainLeft.next();
        right[i] *= m_gainRight.next();
    }
}

double ChannelProcessor::eqResponseDb(const ChannelPreset &preset, double frequency, double sampleRate)
{
    double db = BiquadCoefficients::lowShelf(sampleRate, kLowShelfHz, preset.eqLowDb).magnitudeDb(frequency, sampleRate)
                + BiquadCoefficients::peaking(sampleRate, preset.eqMidFrequency, kMidQ, preset.eqMidDb)
                      .magnitudeDb(frequency, sampleRate)
                + BiquadCoefficients::highShelf(sampleRate, kHighShelfHz, preset.eqHighDb)
                      .magnitudeDb(frequency, sampleRate);
    if (preset.lowCutFrequency > ChannelPreset::kLowCutOffHz)
        db += BiquadCoefficients::highPass(sampleRate, preset.lowCutFrequency, kLowCutQ).magnitudeDb(frequency, sampleRate);
    return db;
}

} // namespace gb::dsp
