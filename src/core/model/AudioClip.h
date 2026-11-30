#pragma once

#include <QString>

#include <cstdint>
#include <memory>
#include <vector>

namespace gb {

/// Immutable block of decoded audio (planar float samples) plus a multi-resolution
/// peak cache for fast waveform drawing.
///
/// Clips are shared between the model (regions), the undo stack and the real-time
/// renderer via std::shared_ptr<const AudioClip>. Because a clip never changes after
/// construction it can be read from any thread without synchronisation.
class AudioClip
{
public:
    struct Peak
    {
        float min = 0.0f;
        float max = 0.0f;
    };

    AudioClip(QString id, QString name, int sampleRate, std::vector<std::vector<float>> channels);

    const QString &id() const { return m_id; }
    const QString &name() const { return m_name; }
    int sampleRate() const { return m_sampleRate; }
    int channelCount() const { return static_cast<int>(m_channels.size()); }
    int64_t frameCount() const { return m_frameCount; }

    /// Pointer to the samples of channel @p channel (0-based). Valid for frameCount() samples.
    const float *channelData(int channel) const { return m_channels[static_cast<size_t>(channel)].data(); }

    /// Returns min/max of all channels within [firstFrame, lastFrame). Approximates at
    /// block granularity for large ranges, exact for small ones.
    Peak peakInRange(int64_t firstFrame, int64_t lastFrame) const;

    static QString createId();

private:
    void buildPeakCache();

    static constexpr int kBaseBlock = 64;
    static constexpr int kLevelFactor = 4;
    static constexpr int kLevels = 5; // 64, 256, 1024, 4096, 16384 frames per peak

    QString m_id;
    QString m_name;
    int m_sampleRate = 0;
    int64_t m_frameCount = 0;
    std::vector<std::vector<float>> m_channels;
    std::vector<std::vector<Peak>> m_peakLevels;
};

using AudioClipPtr = std::shared_ptr<const AudioClip>;

} // namespace gb
