#include "AudioRenderer.h"

#include "dsp/ChannelProcessor.h"
#include "model/AudioRegion.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace gb {

namespace {
constexpr size_t kMaxInputBacklog = 4096;

float blockPeak(const float *data, int frames)
{
    float peak = 0.0f;
    for (int i = 0; i < frames; ++i)
        peak = std::max(peak, std::abs(data[i]));
    return peak;
}
} // namespace

AudioRenderer::AudioRenderer(std::shared_ptr<MasterParameters> master)
    : m_master(std::move(master))
{
    if (!m_master)
        m_master = std::make_shared<MasterParameters>();
}

void AudioRenderer::prepare(double sampleRate)
{
    m_sampleRate = sampleRate;
    const auto n = static_cast<size_t>(kMaxBlock);
    for (auto *buffer : {&m_input, &m_trackLeft, &m_trackRight, &m_ambienceLeft, &m_ambienceRight,
                         &m_reverbLeft, &m_reverbRight})
        buffer->assign(n, 0.0f);

    m_metronome.prepare(sampleRate);
    m_ambience.prepare(sampleRate, {0.45f, 0.65f, 0.9f});
    m_reverb.prepare(sampleRate, {0.86f, 0.35f, 1.0f});
    m_masterGain.prepare(sampleRate);
    m_masterGainInitialised = false;
}

// ---------------------------------------------------------------- control

void AudioRenderer::setGraph(RenderGraphPtr graph)
{
    RenderGraphPtr trash;
    {
        std::lock_guard lock(m_graphMutex);
        trash = std::move(m_retiredGraph); // freed outside the lock, on this (non-audio) thread
        m_pendingGraph = std::move(graph);
        m_graphDirty.store(true, std::memory_order_release);
    }
}

void AudioRenderer::setPosition(int64_t position)
{
    m_seekRequest.store(position);
}

int64_t AudioRenderer::position() const
{
    const int64_t pending = m_seekRequest.load();
    return pending != kNoPosition ? pending : m_position.load();
}

void AudioRenderer::setCycle(bool enabled, int64_t start, int64_t end)
{
    m_cycleStart.store(start);
    m_cycleEnd.store(end);
    m_cycleEnabled.store(enabled && end > start);
}

void AudioRenderer::setTiming(double samplesPerBeat, int beatsPerBar)
{
    m_samplesPerBeat.store(samplesPerBeat);
    m_beatsPerBar.store(std::max(1, beatsPerBar));
}

// ---------------------------------------------------------------- audio thread

void AudioRenderer::acquireGraph()
{
    if (!m_graphDirty.load(std::memory_order_acquire))
        return;
    std::unique_lock lock(m_graphMutex, std::try_to_lock);
    if (!lock.owns_lock())
        return; // GUI is publishing right now; pick it up next block
    m_retiredGraph = std::move(m_graph);
    m_graph = m_pendingGraph;
    m_graphDirty.store(false, std::memory_order_release);
}

void AudioRenderer::process(float *left, float *right, int frames)
{
    acquireGraph();
    int done = 0;
    while (done < frames) {
        const int n = std::min(kMaxBlock, frames - done);
        renderBlock(left + done, right + done, n);
        done += n;
    }
}

void AudioRenderer::renderBlock(float *left, float *right, int frames)
{
    std::fill(left, left + frames, 0.0f);
    std::fill(right, right + frames, 0.0f);

    // Live input (always drained so that it never goes stale).
    if (m_inputRing.available() > kMaxInputBacklog + static_cast<size_t>(frames))
        m_inputRing.discardDownTo(static_cast<size_t>(frames));
    const size_t got = m_inputRing.read(m_input.data(), static_cast<size_t>(frames));
    std::fill(m_input.begin() + static_cast<std::ptrdiff_t>(got), m_input.begin() + frames, 0.0f);

    int64_t position = m_position.load(std::memory_order_relaxed);
    const int64_t seek = m_seekRequest.exchange(kNoPosition);
    if (seek != kNoPosition) {
        position = seek;
        m_metronome.reset();
    }

    const bool playing = m_playing.load();
    const bool cycle = m_cycleEnabled.load() && !m_recording.load();
    const int64_t cycleStart = m_cycleStart.load();
    const int64_t cycleEnd = m_cycleEnd.load();
    const bool cycleValid = cycle && cycleEnd > cycleStart;

    int done = 0;
    while (done < frames) {
        int len = frames - done;
        if (playing && cycleValid && position < cycleEnd)
            len = static_cast<int>(std::min<int64_t>(len, cycleEnd - position));

        renderSegment(left + done, right + done, len, position, playing, m_input.data() + done);
        done += len;

        if (playing) {
            const int64_t before = position;
            position += len;
            if (cycleValid && before < cycleEnd && position >= cycleEnd)
                position = cycleStart;
        }
    }

    // A seek that arrived meanwhile stays pending in m_seekRequest and wins next block.
    m_position.store(position, std::memory_order_relaxed);
}

void AudioRenderer::mixRegions(const RenderGraph::Track &track, int64_t position, int frames, float *left,
                               float *right)
{
    const int64_t blockEnd = position + frames;
    for (const auto &region : track.regions) {
        if (region.start >= blockEnd)
            break; // regions are sorted by start
        const int64_t regionEnd = region.start + region.length;
        if (regionEnd <= position || !region.clip)
            continue;

        const int64_t from = std::max(position, region.start);
        const int64_t to = std::min(blockEnd, regionEnd);
        const int64_t clipFrame = region.offset + (from - region.start);
        const int64_t clipFrames = region.clip->frameCount();
        const auto count = static_cast<int>(std::min(to - from, clipFrames - clipFrame));
        if (count <= 0)
            continue;

        const int outOffset = static_cast<int>(from - position);
        const float *srcL = region.clip->channelData(0) + clipFrame;
        const float *srcR = region.clip->channelCount() > 1 ? region.clip->channelData(1) + clipFrame : srcL;
        const float g = region.gain;
        const int64_t firstRel = from - region.start;
        const bool inFade = (region.fadeIn > 0 && firstRel < region.fadeIn)
                            || (region.fadeOut > 0 && firstRel + count > region.length - region.fadeOut);
        if (!inFade) {
            for (int i = 0; i < count; ++i) {
                left[outOffset + i] += srcL[i] * g;
                right[outOffset + i] += srcR[i] * g;
            }
        } else {
            for (int i = 0; i < count; ++i) {
                const float e = g * fadeEnvelope(firstRel + i, region.length, region.fadeIn, region.fadeOut);
                left[outOffset + i] += srcL[i] * e;
                right[outOffset + i] += srcR[i] * e;
            }
        }
    }
}

void AudioRenderer::renderSegment(float *left, float *right, int frames, int64_t position, bool playing,
                                  const float *input)
{
    const auto n = static_cast<size_t>(frames);
    std::fill_n(m_ambienceLeft.begin(), n, 0.0f);
    std::fill_n(m_ambienceRight.begin(), n, 0.0f);
    std::fill_n(m_reverbLeft.begin(), n, 0.0f);
    std::fill_n(m_reverbRight.begin(), n, 0.0f);

    if (m_graph) {
        bool anySolo = false;
        for (const auto &track : m_graph->tracks)
            anySolo = anySolo || track.parameters->solo.load(std::memory_order_relaxed);

        float *tl = m_trackLeft.data();
        float *tr = m_trackRight.data();

        for (const auto &track : m_graph->tracks) {
            ChannelParameters &params = *track.parameters;
            std::fill_n(tl, n, 0.0f);
            std::fill_n(tr, n, 0.0f);

            if (playing)
                mixRegions(track, position, frames, tl, tr);

            float inputPeak = 0.0f;
            const bool monitoring = params.monitoring.load(std::memory_order_relaxed);
            if (track.receivesInput) {
                inputPeak = blockPeak(input, frames);
                if (monitoring) {
                    for (int i = 0; i < frames; ++i) {
                        tl[i] += input[i];
                        tr[i] += input[i];
                    }
                }
            }

            track.processor->processInserts(tl, tr, frames, params);
            const bool audible = !params.muted.load(std::memory_order_relaxed)
                                 && (!anySolo || params.solo.load(std::memory_order_relaxed));
            track.processor->processFader(tl, tr, frames, params, audible);

            float peakL = blockPeak(tl, frames);
            float peakR = blockPeak(tr, frames);
            if (track.receivesInput && !monitoring) {
                peakL = std::max(peakL, inputPeak);
                peakR = std::max(peakR, inputPeak);
            }
            updatePeak(params.peakLeft, peakL);
            updatePeak(params.peakRight, peakR);

            const float ambienceSend = params.ambienceSend.load(std::memory_order_relaxed);
            const float reverbSend = params.reverbSend.load(std::memory_order_relaxed);
            for (int i = 0; i < frames; ++i) {
                left[i] += tl[i];
                right[i] += tr[i];
                m_ambienceLeft[static_cast<size_t>(i)] += tl[i] * ambienceSend;
                m_ambienceRight[static_cast<size_t>(i)] += tr[i] * ambienceSend;
                m_reverbLeft[static_cast<size_t>(i)] += tl[i] * reverbSend;
                m_reverbRight[static_cast<size_t>(i)] += tr[i] * reverbSend;
            }
        }
    }

    // Effect returns (always processed so tails ring out after stop).
    m_ambience.processAdding(m_ambienceLeft.data(), m_ambienceRight.data(), left, right, frames,
                             m_master->ambienceReturn.load(std::memory_order_relaxed));
    m_reverb.processAdding(m_reverbLeft.data(), m_reverbRight.data(), left, right, frames,
                           m_master->reverbReturn.load(std::memory_order_relaxed));

    // Master fader
    m_masterGain.setTarget(m_master->gain.load(std::memory_order_relaxed));
    if (!m_masterGainInitialised) {
        m_masterGain.snapToTarget();
        m_masterGainInitialised = true;
    }
    for (int i = 0; i < frames; ++i) {
        const float g = m_masterGain.next();
        left[i] *= g;
        right[i] *= g;
    }

    // Metronome / count-in (independent of the master fader)
    if (playing) {
        const bool countIn = position < m_countInEnd.load();
        if (m_metronomeEnabled.load() || countIn) {
            m_metronome.render(left, right, frames, position, m_samplesPerBeat.load(), m_beatsPerBar.load(),
                               m_master->metronomeLevel.load(std::memory_order_relaxed));
        }
    }

    updatePeak(m_master->peakLeft, blockPeak(left, frames));
    updatePeak(m_master->peakRight, blockPeak(right, frames));

    // Protect ears and speakers.
    for (int i = 0; i < frames; ++i) {
        left[i] = std::clamp(left[i], -1.0f, 1.0f);
        right[i] = std::clamp(right[i], -1.0f, 1.0f);
    }
}

} // namespace gb
