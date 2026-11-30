#pragma once

#include "AudioEncoder.h"
#include "io/WavFile.h"

#include <QByteArray>
#include <QSaveFile>

#include <memory>

namespace gb {

/// Uncompressed RIFF/WAVE (16/24-bit PCM or 32-bit float).
class WavEncoder : public AudioEncoder
{
public:
    explicit WavEncoder(WavFile::SampleFormat format)
        : m_format(format)
    {
    }

    bool open(const QString &path, int sampleRate, int channels, QString *error) override;
    bool write(const float *const *channels, int frames, QString *error) override;
    bool finish(QString *error) override;
    void abort() override;

private:
    WavFile::SampleFormat m_format;
    std::unique_ptr<WavFile::Writer> m_writer;
};

/// Uncompressed AIFF (big-endian 16/24-bit PCM).
class AiffEncoder : public AudioEncoder
{
public:
    explicit AiffEncoder(int bitsPerSample)
        : m_bits(bitsPerSample == 24 ? 24 : 16)
    {
    }

    bool open(const QString &path, int sampleRate, int channels, QString *error) override;
    bool write(const float *const *channels, int frames, QString *error) override;
    bool finish(QString *error) override;
    void abort() override;

    /// IEEE 754 80-bit extended representation of @p value (used for the sample rate).
    static QByteArray toExtended80(double value);

private:
    QByteArray header() const;

    int m_bits;
    int m_sampleRate = 0;
    int m_channels = 0;
    int64_t m_frames = 0;
    std::unique_ptr<QSaveFile> m_file;
    QByteArray m_scratch;
};

} // namespace gb
