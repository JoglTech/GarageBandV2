#pragma once

#include "Metronome.h"
#include "RenderGraph.h"
#include "SpscRingBuffer.h"
#include "dsp/ChannelParameters.h"
#include "dsp/Reverb.h"
#include "dsp/SmoothedValue.h"

#include <atomic>
#include <cstdint>
#include <limits>
#include <memory>
#include <mutex>
#include <vector>

namespace gb {

/// Device-independent mixing engine.
///
/// Thread model:
///  * Control methods (setGraph, setPlaying, setPosition, ...) are called from the
///    GUI thread and are thread-safe (atomics / try-lock hand-over).
///  * process() is called from exactly one audio thread and never allocates or blocks.
///
/// The same class is used for real-time playback and for offline mixdown.
class AudioRenderer
{
public:
    static constexpr int kMaxBlock = 1024;
    static constexpr int64_t kNoPosition = std::numeric_limits<int64_t>::min();

    explicit AudioRenderer(std::shared_ptr<MasterParameters> master);

    /// Allocates all buffers. Not real-time safe; call before processing starts.
    void prepare(double sampleRate);
    double sampleRate() const { return m_sampleRate; }

    // ---- Control (any thread) ------------------------------------------------
    void setGraph(RenderGraphPtr graph);
    void setPlaying(bool playing) { m_playing.store(playing); }
    bool isPlaying() const { return m_playing.load(); }
    void setPosition(int64_t position);
    int64_t position() const;
    void setCycle(bool enabled, int64_t start, int64_t end);
    void setTiming(double samplesPerBeat, int beatsPerBar);
    void setMetronomeEnabled(bool enabled) { m_metronomeEnabled.store(enabled); }
    /// Metronome clicks are forced while the position is below @p end (count-in).
    void setCountInEnd(int64_t end) { m_countInEnd.store(end); }
    /// While recording the cycle is ignored (linear recording).
    void setRecording(bool recording) { m_recording.store(recording); }

    /// Live input (mono, project sample rate) for input monitoring.
    SpscRingBuffer<float> &inputBuffer() { return m_inputRing; }

    // ---- Audio thread ----------------------------------------------------------
    /// Renders @p frames stereo frames into planar buffers (overwrites them).
    void process(float *left, float *right, int frames);

private:
    void acquireGraph();
    void renderBlock(float *left, float *right, int frames);
    void renderSegment(float *left, float *right, int frames, int64_t position, bool playing,
                       const float *input);
    static void mixRegions(const RenderGraph::Track &track, int64_t position, int frames, float *left,
                           float *right);

    std::shared_ptr<MasterParameters> m_master;
    double m_sampleRate = 48000.0;

    // Graph hand-over
    std::mutex m_graphMutex;
    RenderGraphPtr m_pendingGraph;
    RenderGraphPtr m_retiredGraph;
    std::atomic<bool> m_graphDirty{false};
    RenderGraphPtr m_graph; // audio thread only

    // Transport
    std::atomic<bool> m_playing{false};
    std::atomic<int64_t> m_position{0};
    std::atomic<int64_t> m_seekRequest{kNoPosition};
    std::atomic<bool> m_cycleEnabled{false};
    std::atomic<int64_t> m_cycleStart{0};
    std::atomic<int64_t> m_cycleEnd{0};
    std::atomic<double> m_samplesPerBeat{24000.0};
    std::atomic<int> m_beatsPerBar{4};
    std::atomic<bool> m_metronomeEnabled{false};
    std::atomic<int64_t> m_countInEnd{kNoPosition};
    std::atomic<bool> m_recording{false};

    // DSP (audio thread only)
    Metronome m_metronome;
    dsp::Reverb m_ambience;
    dsp::Reverb m_reverb;
    dsp::SmoothedValue m_masterGain;
    bool m_masterGainInitialised = false;

    SpscRingBuffer<float> m_inputRing{1u << 16};

    std::vector<float> m_input;
    std::vector<float> m_trackLeft, m_trackRight;
    std::vector<float> m_ambienceLeft, m_ambienceRight;
    std::vector<float> m_reverbLeft, m_reverbRight;
};

} // namespace gb
