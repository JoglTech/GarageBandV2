#pragma once

#include <array>
#include <vector>

namespace gb::dsp {

/// Stereo Schroeder/Moorer reverb after Jezar's public-domain "Freeverb".
/// Produces only the wet signal (it is used on send/return buses).
class Reverb
{
public:
    struct Settings
    {
        float roomSize = 0.5f; ///< 0..1
        float damping = 0.5f;  ///< 0..1
        float width = 1.0f;    ///< 0..1
    };

    /// Allocates all delay lines. Must not be called from the audio thread while processing.
    void prepare(double sampleRate, const Settings &settings);
    void reset();

    /// Reads @p inLeft / @p inRight and *adds* the wet signal scaled by @p level to the outputs.
    void processAdding(const float *inLeft, const float *inRight, float *outLeft, float *outRight,
                       int frames, float level);

private:
    class Comb
    {
    public:
        void setSize(int size);
        void clear();
        void setFeedback(float f) { m_feedback = f; }
        void setDamping(float d)
        {
            m_damp1 = d;
            m_damp2 = 1.0f - d;
        }
        float process(float input);

    private:
        std::vector<float> m_buffer;
        int m_index = 0;
        float m_feedback = 0.0f;
        float m_filterStore = 0.0f;
        float m_damp1 = 0.0f;
        float m_damp2 = 1.0f;
    };

    class Allpass
    {
    public:
        void setSize(int size);
        void clear();
        float process(float input);

    private:
        std::vector<float> m_buffer;
        int m_index = 0;
    };

    static constexpr int kCombs = 8;
    static constexpr int kAllpasses = 4;

    std::array<Comb, kCombs> m_combL, m_combR;
    std::array<Allpass, kAllpasses> m_allpassL, m_allpassR;
    float m_wet1 = 1.0f;
    float m_wet2 = 0.0f;
};

} // namespace gb::dsp
