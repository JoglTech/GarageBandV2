#include "Dynamics.h"

#include "DspMath.h"

#include <algorithm>
#include <cmath>

namespace gb::dsp {

namespace {
float timeCoefficient(double sampleRate, double seconds)
{
    return static_cast<float>(std::exp(-1.0 / (seconds * sampleRate)));
}
} // namespace

// ---------------------------------------------------------------- Compressor

void Compressor::prepare(double sampleRate)
{
    m_attackCoeff = timeCoefficient(sampleRate, 0.005);
    m_releaseCoeff = timeCoefficient(sampleRate, 0.120);
    reset();
}

void Compressor::reset()
{
    m_envelopeDb = 0.0f;
}

float Compressor::thresholdForAmount(float amount)
{
    return -36.0f * std::clamp(amount, 0.0f, 1.0f);
}

float Compressor::ratioForAmount(float amount)
{
    return 1.0f + 7.0f * std::clamp(amount, 0.0f, 1.0f);
}

float Compressor::makeupForAmount(float amount)
{
    const float threshold = thresholdForAmount(amount);
    const float ratio = ratioForAmount(amount);
    // Compensate roughly half of the reduction a full-scale signal would get.
    return -threshold * (1.0f - 1.0f / ratio) * 0.5f;
}

void Compressor::setAmount(float amount)
{
    amount = std::clamp(amount, 0.0f, 1.0f);
    if (amount == m_amount)
        return;
    m_amount = amount;
    m_thresholdDb = thresholdForAmount(amount);
    m_ratio = ratioForAmount(amount);
    m_makeupDb = makeupForAmount(amount);
}

void Compressor::process(float *left, float *right, int frames)
{
    const float slope = 1.0f - 1.0f / m_ratio;
    for (int i = 0; i < frames; ++i) {
        const float level = std::max(std::abs(left[i]), std::abs(right[i]));
        const float levelDb = gainToDb(level);
        const float over = levelDb - m_thresholdDb;
        const float targetReduction = over > 0.0f ? over * slope : 0.0f;

        const float coeff = targetReduction > m_envelopeDb ? m_attackCoeff : m_releaseCoeff;
        m_envelopeDb = targetReduction + coeff * (m_envelopeDb - targetReduction);

        const float gain = dbToGain(m_makeupDb - m_envelopeDb);
        left[i] *= gain;
        right[i] *= gain;
    }
}

// ---------------------------------------------------------------- NoiseGate

void NoiseGate::prepare(double sampleRate)
{
    m_envelopeRelease = timeCoefficient(sampleRate, 0.050);
    m_openCoeff = timeCoefficient(sampleRate, 0.001);
    m_closeCoeff = timeCoefficient(sampleRate, 0.080);
    m_holdSamples = static_cast<int>(sampleRate * 0.040);
    reset();
}

void NoiseGate::reset()
{
    m_envelope = 0.0f;
    m_gain = 1.0f;
    m_holdCounter = 0;
}

void NoiseGate::process(float *left, float *right, int frames)
{
    const float threshold = dbToGain(m_thresholdDb);
    for (int i = 0; i < frames; ++i) {
        const float level = std::max(std::abs(left[i]), std::abs(right[i]));
        m_envelope = level > m_envelope ? level : level + m_envelopeRelease * (m_envelope - level);

        float target = 0.0f;
        if (m_envelope >= threshold) {
            target = 1.0f;
            m_holdCounter = m_holdSamples;
        } else if (m_holdCounter > 0) {
            target = 1.0f;
            --m_holdCounter;
        }

        const float coeff = target > m_gain ? m_openCoeff : m_closeCoeff;
        m_gain = target + coeff * (m_gain - target);

        left[i] *= m_gain;
        right[i] *= m_gain;
    }
}

} // namespace gb::dsp
