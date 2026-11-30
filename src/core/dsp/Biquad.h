#pragma once

namespace gb::dsp {

/// Normalised biquad coefficients (a0 == 1). Factory functions implement the
/// formulas from Robert Bristow-Johnson's "Audio EQ Cookbook".
struct BiquadCoefficients
{
    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;

    static BiquadCoefficients identity() { return {}; }
    static BiquadCoefficients lowShelf(double sampleRate, double frequency, double gainDb);
    static BiquadCoefficients highShelf(double sampleRate, double frequency, double gainDb);
    static BiquadCoefficients peaking(double sampleRate, double frequency, double q, double gainDb);
    static BiquadCoefficients highPass(double sampleRate, double frequency, double q);

    /// Magnitude response in dB at @p frequency.
    double magnitudeDb(double frequency, double sampleRate) const;
};

/// Transposed direct form II biquad filter (one channel).
class Biquad
{
public:
    void setCoefficients(const BiquadCoefficients &c) { m_c = c; }
    void reset() { m_z1 = m_z2 = 0.0; }

    float process(float x)
    {
        const double in = x;
        const double out = m_c.b0 * in + m_z1;
        m_z1 = m_c.b1 * in - m_c.a1 * out + m_z2;
        m_z2 = m_c.b2 * in - m_c.a2 * out;
        return static_cast<float>(out);
    }

private:
    BiquadCoefficients m_c;
    double m_z1 = 0.0;
    double m_z2 = 0.0;
};

} // namespace gb::dsp
