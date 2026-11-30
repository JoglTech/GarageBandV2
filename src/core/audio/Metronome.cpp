#include "Metronome.h"

#include "dsp/DspMath.h"

#include <cmath>

namespace gb {

void Metronome::prepare(double sampleRate)
{
    m_sampleRate = sampleRate;
    m_clickLength = static_cast<int>(sampleRate * 0.035);
    m_decay = static_cast<float>(std::exp(-1.0 / (0.008 * sampleRate)));
    reset();
}

void Metronome::reset()
{
    m_remaining = 0;
    m_phase = 0.0;
    m_envelope = 0.0f;
}

void Metronome::trigger(bool accent)
{
    const double frequency = accent ? 1760.0 : 1320.0;
    m_phaseIncrement = 2.0 * dsp::kPi * frequency / m_sampleRate;
    m_phase = 0.0;
    m_envelope = 1.0f;
    m_amplitude = accent ? 0.9f : 0.6f;
    m_remaining = m_clickLength;
}

void Metronome::render(float *left, float *right, int frames, int64_t position, double samplesPerBeat,
                       int beatsPerBar, float level)
{
    if (samplesPerBeat <= 1.0 || beatsPerBar <= 0)
        return;

    // First beat whose (rounded) sample position is at or after the block start.
    // Beat k sits at round(k * samplesPerBeat); using the same formula everywhere
    // guarantees that consecutive blocks neither skip nor repeat a click.
    auto beatAt = [samplesPerBeat](int64_t k) {
        return static_cast<int64_t>(std::llround(static_cast<double>(k) * samplesPerBeat));
    };
    auto beatIndex = static_cast<int64_t>(std::floor(static_cast<double>(position) / samplesPerBeat));
    while (beatAt(beatIndex) < position)
        ++beatIndex;
    int64_t nextBeatSample = beatAt(beatIndex);

    for (int i = 0; i < frames; ++i) {
        const int64_t sample = position + i;
        if (sample == nextBeatSample) {
            const int64_t inBar = ((beatIndex % beatsPerBar) + beatsPerBar) % beatsPerBar;
            trigger(inBar == 0);
            ++beatIndex;
            nextBeatSample = beatAt(beatIndex);
        }
        if (m_remaining > 0) {
            const float s = static_cast<float>(std::sin(m_phase)) * m_envelope * m_amplitude * level;
            m_phase += m_phaseIncrement;
            m_envelope *= m_decay;
            --m_remaining;
            left[i] += s;
            right[i] += s;
        }
    }
}

} // namespace gb
