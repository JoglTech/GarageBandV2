#include "Biquad.h"

#include "DspMath.h"

#include <algorithm>
#include <cmath>
#include <complex>

namespace gb::dsp {

namespace {

double clampFrequency(double sampleRate, double frequency)
{
    return std::clamp(frequency, 10.0, sampleRate * 0.45);
}

BiquadCoefficients normalise(double b0, double b1, double b2, double a0, double a1, double a2)
{
    BiquadCoefficients c;
    c.b0 = b0 / a0;
    c.b1 = b1 / a0;
    c.b2 = b2 / a0;
    c.a1 = a1 / a0;
    c.a2 = a2 / a0;
    return c;
}

} // namespace

BiquadCoefficients BiquadCoefficients::lowShelf(double sampleRate, double frequency, double gainDb)
{
    const double A = std::pow(10.0, gainDb / 40.0);
    const double w0 = 2.0 * kPi * clampFrequency(sampleRate, frequency) / sampleRate;
    const double cosw = std::cos(w0);
    const double alpha = std::sin(w0) / 2.0 * std::sqrt(2.0); // shelf slope S = 1
    const double sqA2alpha = 2.0 * std::sqrt(A) * alpha;

    return normalise(A * ((A + 1) - (A - 1) * cosw + sqA2alpha),
                     2 * A * ((A - 1) - (A + 1) * cosw),
                     A * ((A + 1) - (A - 1) * cosw - sqA2alpha),
                     (A + 1) + (A - 1) * cosw + sqA2alpha,
                     -2 * ((A - 1) + (A + 1) * cosw),
                     (A + 1) + (A - 1) * cosw - sqA2alpha);
}

BiquadCoefficients BiquadCoefficients::highShelf(double sampleRate, double frequency, double gainDb)
{
    const double A = std::pow(10.0, gainDb / 40.0);
    const double w0 = 2.0 * kPi * clampFrequency(sampleRate, frequency) / sampleRate;
    const double cosw = std::cos(w0);
    const double alpha = std::sin(w0) / 2.0 * std::sqrt(2.0);
    const double sqA2alpha = 2.0 * std::sqrt(A) * alpha;

    return normalise(A * ((A + 1) + (A - 1) * cosw + sqA2alpha),
                     -2 * A * ((A - 1) + (A + 1) * cosw),
                     A * ((A + 1) + (A - 1) * cosw - sqA2alpha),
                     (A + 1) - (A - 1) * cosw + sqA2alpha,
                     2 * ((A - 1) - (A + 1) * cosw),
                     (A + 1) - (A - 1) * cosw - sqA2alpha);
}

BiquadCoefficients BiquadCoefficients::peaking(double sampleRate, double frequency, double q, double gainDb)
{
    const double A = std::pow(10.0, gainDb / 40.0);
    const double w0 = 2.0 * kPi * clampFrequency(sampleRate, frequency) / sampleRate;
    const double cosw = std::cos(w0);
    const double alpha = std::sin(w0) / (2.0 * std::max(q, 0.05));

    return normalise(1 + alpha * A, -2 * cosw, 1 - alpha * A, 1 + alpha / A, -2 * cosw, 1 - alpha / A);
}

BiquadCoefficients BiquadCoefficients::highPass(double sampleRate, double frequency, double q)
{
    const double w0 = 2.0 * kPi * clampFrequency(sampleRate, frequency) / sampleRate;
    const double cosw = std::cos(w0);
    const double alpha = std::sin(w0) / (2.0 * std::max(q, 0.05));

    return normalise((1 + cosw) / 2, -(1 + cosw), (1 + cosw) / 2, 1 + alpha, -2 * cosw, 1 - alpha);
}

double BiquadCoefficients::magnitudeDb(double frequency, double sampleRate) const
{
    const double w = 2.0 * kPi * frequency / sampleRate;
    const std::complex<double> z1 = std::polar(1.0, -w);
    const std::complex<double> z2 = z1 * z1;
    const std::complex<double> num = b0 + b1 * z1 + b2 * z2;
    const std::complex<double> den = 1.0 + a1 * z1 + a2 * z2;
    const double mag = std::abs(num / den);
    return 20.0 * std::log10(std::max(mag, 1.0e-9));
}

} // namespace gb::dsp
