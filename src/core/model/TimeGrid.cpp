#include "TimeGrid.h"

#include <algorithm>
#include <cmath>

namespace gb {

TimeGrid::TimeGrid(double sampleRate, double bpm, int numerator, int denominator)
    : m_sampleRate(sampleRate > 0.0 ? sampleRate : 48000.0)
    , m_bpm(std::clamp(bpm, 20.0, 400.0))
    , m_numerator(std::clamp(numerator, 1, 32))
    , m_denominator(denominator > 0 ? denominator : 4)
{
}

double TimeGrid::samplesPerBeat() const
{
    return m_sampleRate * 60.0 / m_bpm;
}

int64_t TimeGrid::sampleAtBeat(double beat) const
{
    return static_cast<int64_t>(std::llround(beat * samplesPerBeat()));
}

TimeGrid::Position TimeGrid::positionAt(int64_t sample) const
{
    // Small epsilon so that a sample sitting exactly on a beat boundary (after
    // rounding) is reported as that beat and not the previous one.
    const double beats = beatsAt(sample) + 1e-9;
    const double wholeBeats = std::floor(beats);
    const auto beatIndex = static_cast<int64_t>(wholeBeats);

    auto floorDiv = [](int64_t a, int64_t b) {
        int64_t q = a / b;
        if ((a % b != 0) && ((a < 0) != (b < 0)))
            --q;
        return q;
    };

    Position p;
    const int64_t barIndex = floorDiv(beatIndex, m_numerator);
    p.bar = static_cast<int>(barIndex + 1);
    p.beat = static_cast<int>(beatIndex - barIndex * m_numerator) + 1;
    p.division = std::clamp(static_cast<int>(std::floor((beats - wholeBeats) * 4.0)) + 1, 1, 4);
    return p;
}

int64_t TimeGrid::snap(int64_t sample, double gridBeats) const
{
    if (gridBeats <= 0.0)
        return sample;
    const double step = gridBeats * samplesPerBeat();
    return static_cast<int64_t>(std::llround(std::round(static_cast<double>(sample) / step) * step));
}

QString TimeGrid::formatClock(int64_t sample, double sampleRate)
{
    const bool negative = sample < 0;
    const double seconds = std::abs(static_cast<double>(sample)) / (sampleRate > 0 ? sampleRate : 48000.0);
    const auto tenths = static_cast<int64_t>(std::floor(seconds * 10.0));
    const int64_t minutes = tenths / 600;
    const int64_t secs = (tenths / 10) % 60;
    const int64_t t = tenths % 10;
    return QStringLiteral("%1%2:%3.%4")
        .arg(negative ? QStringLiteral("-") : QString())
        .arg(minutes, 2, 10, QLatin1Char('0'))
        .arg(secs, 2, 10, QLatin1Char('0'))
        .arg(t);
}

} // namespace gb
