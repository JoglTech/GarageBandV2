#pragma once

#include <cmath>

namespace gb::dsp {

/// One-pole parameter smoother to avoid zipper noise when knobs move.
class SmoothedValue
{
public:
    void prepare(double sampleRate, double timeSeconds = 0.015)
    {
        m_coefficient = static_cast<float>(1.0 - std::exp(-1.0 / (timeSeconds * sampleRate)));
    }

    void setTarget(float target) { m_target = target; }
    void snapToTarget() { m_current = m_target; }
    float current() const { return m_current; }
    bool isSmoothing() const { return std::abs(m_target - m_current) > 1.0e-5f; }

    float next()
    {
        m_current += (m_target - m_current) * m_coefficient;
        return m_current;
    }

private:
    float m_current = 0.0f;
    float m_target = 0.0f;
    float m_coefficient = 1.0f;
};

} // namespace gb::dsp
