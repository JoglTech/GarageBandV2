#include "Reverb.h"

#include "DspMath.h"

#include <algorithm>
#include <cmath>

namespace gb::dsp {

namespace {
constexpr std::array<int, 8> kCombTuning = {1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617};
constexpr std::array<int, 4> kAllpassTuning = {556, 441, 341, 225};
constexpr int kStereoSpread = 23;
constexpr float kFixedGain = 0.015f;
constexpr float kScaleRoom = 0.28f;
constexpr float kOffsetRoom = 0.7f;
constexpr float kScaleDamp = 0.4f;
constexpr float kAllpassFeedback = 0.5f;
constexpr float kWetScale = 3.0f;
} // namespace

void Reverb::Comb::setSize(int size)
{
    m_buffer.assign(static_cast<size_t>(std::max(1, size)), 0.0f);
    m_index = 0;
    m_filterStore = 0.0f;
}

void Reverb::Comb::clear()
{
    std::fill(m_buffer.begin(), m_buffer.end(), 0.0f);
    m_filterStore = 0.0f;
}

float Reverb::Comb::process(float input)
{
    const float output = m_buffer[static_cast<size_t>(m_index)];
    m_filterStore = flushDenormal(output * m_damp2 + m_filterStore * m_damp1);
    m_buffer[static_cast<size_t>(m_index)] = flushDenormal(input + m_filterStore * m_feedback);
    if (++m_index >= static_cast<int>(m_buffer.size()))
        m_index = 0;
    return output;
}

void Reverb::Allpass::setSize(int size)
{
    m_buffer.assign(static_cast<size_t>(std::max(1, size)), 0.0f);
    m_index = 0;
}

void Reverb::Allpass::clear()
{
    std::fill(m_buffer.begin(), m_buffer.end(), 0.0f);
}

float Reverb::Allpass::process(float input)
{
    const float buffered = m_buffer[static_cast<size_t>(m_index)];
    const float output = -input + buffered;
    m_buffer[static_cast<size_t>(m_index)] = flushDenormal(input + buffered * kAllpassFeedback);
    if (++m_index >= static_cast<int>(m_buffer.size()))
        m_index = 0;
    return output;
}

void Reverb::prepare(double sampleRate, const Settings &settings)
{
    const double scale = sampleRate / 44100.0;
    const float feedback = std::clamp(settings.roomSize, 0.0f, 1.0f) * kScaleRoom + kOffsetRoom;
    const float damping = std::clamp(settings.damping, 0.0f, 1.0f) * kScaleDamp;

    for (int i = 0; i < kCombs; ++i) {
        m_combL[i].setSize(static_cast<int>(std::lround(kCombTuning[i] * scale)));
        m_combR[i].setSize(static_cast<int>(std::lround((kCombTuning[i] + kStereoSpread) * scale)));
        for (Comb *c : {&m_combL[i], &m_combR[i]}) {
            c->setFeedback(feedback);
            c->setDamping(damping);
        }
    }
    for (int i = 0; i < kAllpasses; ++i) {
        m_allpassL[i].setSize(static_cast<int>(std::lround(kAllpassTuning[i] * scale)));
        m_allpassR[i].setSize(static_cast<int>(std::lround((kAllpassTuning[i] + kStereoSpread) * scale)));
    }

    const float width = std::clamp(settings.width, 0.0f, 1.0f);
    m_wet1 = kWetScale * (width / 2.0f + 0.5f);
    m_wet2 = kWetScale * ((1.0f - width) / 2.0f);
}

void Reverb::reset()
{
    for (auto &c : m_combL) c.clear();
    for (auto &c : m_combR) c.clear();
    for (auto &a : m_allpassL) a.clear();
    for (auto &a : m_allpassR) a.clear();
}

void Reverb::processAdding(const float *inLeft, const float *inRight, float *outLeft, float *outRight,
                           int frames, float level)
{
    for (int i = 0; i < frames; ++i) {
        const float input = (inLeft[i] + inRight[i]) * kFixedGain;
        float l = 0.0f;
        float r = 0.0f;
        for (int c = 0; c < kCombs; ++c) {
            l += m_combL[c].process(input);
            r += m_combR[c].process(input);
        }
        for (int a = 0; a < kAllpasses; ++a) {
            l = m_allpassL[a].process(l);
            r = m_allpassR[a].process(r);
        }
        outLeft[i] += (l * m_wet1 + r * m_wet2) * level;
        outRight[i] += (r * m_wet1 + l * m_wet2) * level;
    }
}

} // namespace gb::dsp
