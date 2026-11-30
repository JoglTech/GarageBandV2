#pragma once

#include <QString>

#include <cstdint>

namespace gb {

/// Musical time conversion for a constant tempo and time signature.
/// A "beat" is one note of the time signature's denominator (e.g. a quarter in 4/4).
class TimeGrid
{
public:
    struct Position
    {
        int bar = 1;      ///< 1-based (may be <= 0 during count-in)
        int beat = 1;     ///< 1-based within the bar
        int division = 1; ///< 1-based sixteenth within the beat (1..4)
    };

    TimeGrid() = default;
    TimeGrid(double sampleRate, double bpm, int numerator, int denominator);

    double sampleRate() const { return m_sampleRate; }
    double bpm() const { return m_bpm; }
    int numerator() const { return m_numerator; }
    int denominator() const { return m_denominator; }

    double samplesPerBeat() const;
    double samplesPerBar() const { return samplesPerBeat() * m_numerator; }

    double beatsAt(int64_t sample) const { return static_cast<double>(sample) / samplesPerBeat(); }
    int64_t sampleAtBeat(double beat) const;
    int64_t sampleAtBar(double bar) const { return sampleAtBeat((bar - 1.0) * m_numerator); }

    Position positionAt(int64_t sample) const;

    /// Rounds @p sample to the nearest multiple of @p gridBeats beats.
    int64_t snap(int64_t sample, double gridBeats) const;

    /// "mm:ss.t" style clock string.
    static QString formatClock(int64_t sample, double sampleRate);

private:
    double m_sampleRate = 48000.0;
    double m_bpm = 120.0;
    int m_numerator = 4;
    int m_denominator = 4;
};

} // namespace gb
