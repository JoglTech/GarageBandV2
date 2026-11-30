#pragma once

#include <cstdint>

namespace gb {

/// Synthesises metronome clicks aligned to the beat grid.
class Metronome
{
public:
    void prepare(double sampleRate);
    void reset();

    /// Adds clicks for the timeline range [position, position + frames) to the buffers.
    void render(float *left, float *right, int frames, int64_t position, double samplesPerBeat,
                int beatsPerBar, float level);

private:
    void trigger(bool accent);

    double m_sampleRate = 48000.0;
    int m_remaining = 0;
    double m_phase = 0.0;
    double m_phaseIncrement = 0.0;
    float m_envelope = 0.0f;
    float m_decay = 0.0f;
    float m_amplitude = 0.0f;
    int m_clickLength = 0;
};

} // namespace gb
