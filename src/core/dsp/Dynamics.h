#pragma once

namespace gb::dsp {

/// Stereo-linked feed-forward compressor driven by a single "amount" macro
/// (like GarageBand's Smart Control): 0 = transparent, 1 = heavy compression.
class Compressor
{
public:
    void prepare(double sampleRate);
    void reset();

    /// Updates threshold / ratio / make-up gain from the macro (cheap, call per block).
    void setAmount(float amount);

    /// Processes the block in place.
    void process(float *left, float *right, int frames);

    /// Current gain reduction in dB (positive value).
    float gainReductionDb() const { return m_envelopeDb; }

    static float thresholdForAmount(float amount);
    static float ratioForAmount(float amount);
    static float makeupForAmount(float amount);

private:
    float m_attackCoeff = 0.0f;
    float m_releaseCoeff = 0.0f;
    float m_thresholdDb = 0.0f;
    float m_ratio = 1.0f;
    float m_makeupDb = 0.0f;
    float m_envelopeDb = 0.0f;
    float m_amount = -1.0f;
};

/// Simple noise gate with hold and smooth gain changes.
class NoiseGate
{
public:
    void prepare(double sampleRate);
    void reset();
    void setThresholdDb(float thresholdDb) { m_thresholdDb = thresholdDb; }
    void process(float *left, float *right, int frames);

private:
    float m_thresholdDb = -60.0f;
    float m_envelope = 0.0f;
    float m_envelopeRelease = 0.0f;
    float m_gain = 1.0f;
    float m_openCoeff = 0.0f;
    float m_closeCoeff = 0.0f;
    int m_holdSamples = 0;
    int m_holdCounter = 0;
};

} // namespace gb::dsp
