#include "AudioClip.h"

#include <QUuid>

#include <algorithm>
#include <limits>

namespace gb {

namespace {
// Start values for min/max scans ("nothing seen yet").
constexpr float kEmptyMin = std::numeric_limits<float>::max();
constexpr float kEmptyMax = std::numeric_limits<float>::lowest();
} // namespace

AudioClip::AudioClip(QString id, QString name, int sampleRate, std::vector<std::vector<float>> channels)
    : m_id(std::move(id))
    , m_name(std::move(name))
    , m_sampleRate(sampleRate)
    , m_channels(std::move(channels))
{
    if (m_channels.empty())
        m_channels.emplace_back();

    // All channels must have identical length; truncate defensively to the shortest one.
    size_t frames = m_channels.front().size();
    for (const auto &ch : m_channels)
        frames = std::min(frames, ch.size());
    for (auto &ch : m_channels)
        ch.resize(frames);

    m_frameCount = static_cast<int64_t>(frames);
    buildPeakCache();
}

QString AudioClip::createId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

void AudioClip::buildPeakCache()
{
    m_peakLevels.clear();
    m_peakLevels.resize(kLevels);

    // Level 0 from raw samples.
    const int64_t blocks0 = (m_frameCount + kBaseBlock - 1) / kBaseBlock;
    auto &level0 = m_peakLevels[0];
    level0.resize(static_cast<size_t>(blocks0));
    for (int64_t b = 0; b < blocks0; ++b) {
        const int64_t first = b * kBaseBlock;
        const int64_t last = std::min(first + kBaseBlock, m_frameCount);
        Peak p{kEmptyMin, kEmptyMax};
        for (const auto &ch : m_channels) {
            for (int64_t i = first; i < last; ++i) {
                const float s = ch[static_cast<size_t>(i)];
                p.min = std::min(p.min, s);
                p.max = std::max(p.max, s);
            }
        }
        if (p.min > p.max)
            p = Peak{};
        level0[static_cast<size_t>(b)] = p;
    }

    // Higher levels aggregate the previous one.
    for (int level = 1; level < kLevels; ++level) {
        const auto &prev = m_peakLevels[static_cast<size_t>(level - 1)];
        auto &cur = m_peakLevels[static_cast<size_t>(level)];
        const size_t count = (prev.size() + kLevelFactor - 1) / kLevelFactor;
        cur.resize(count);
        for (size_t b = 0; b < count; ++b) {
            Peak p{kEmptyMin, kEmptyMax};
            const size_t first = b * kLevelFactor;
            const size_t last = std::min(first + kLevelFactor, prev.size());
            for (size_t i = first; i < last; ++i) {
                p.min = std::min(p.min, prev[i].min);
                p.max = std::max(p.max, prev[i].max);
            }
            if (p.min > p.max)
                p = Peak{};
            cur[b] = p;
        }
    }
}

AudioClip::Peak AudioClip::peakInRange(int64_t firstFrame, int64_t lastFrame) const
{
    firstFrame = std::clamp<int64_t>(firstFrame, 0, m_frameCount);
    lastFrame = std::clamp<int64_t>(lastFrame, 0, m_frameCount);
    if (lastFrame <= firstFrame) {
        if (firstFrame < m_frameCount)
            lastFrame = firstFrame + 1;
        else
            return {};
    }

    const int64_t span = lastFrame - firstFrame;
    if (span <= 2 * kBaseBlock) {
        Peak p{kEmptyMin, kEmptyMax};
        for (const auto &ch : m_channels) {
            for (int64_t i = firstFrame; i < lastFrame; ++i) {
                const float s = ch[static_cast<size_t>(i)];
                p.min = std::min(p.min, s);
                p.max = std::max(p.max, s);
            }
        }
        return p.min > p.max ? Peak{} : p;
    }

    // Pick the coarsest level whose block size still fits at least twice into the span.
    int level = 0;
    int64_t blockSize = kBaseBlock;
    while (level + 1 < kLevels && blockSize * kLevelFactor * 2 <= span) {
        ++level;
        blockSize *= kLevelFactor;
    }

    const auto &peaks = m_peakLevels[static_cast<size_t>(level)];
    const int64_t firstBlock = firstFrame / blockSize;
    const int64_t lastBlock = std::min<int64_t>((lastFrame + blockSize - 1) / blockSize,
                                                static_cast<int64_t>(peaks.size()));
    Peak p{kEmptyMin, kEmptyMax};
    for (int64_t b = firstBlock; b < lastBlock; ++b) {
        p.min = std::min(p.min, peaks[static_cast<size_t>(b)].min);
        p.max = std::max(p.max, peaks[static_cast<size_t>(b)].max);
    }
    return p.min > p.max ? Peak{} : p;
}

} // namespace gb
