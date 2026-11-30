#include "PcmEncoders.h"

#include <QObject>
#include <QtEndian>

#include <algorithm>
#include <cmath>
#include <limits>

namespace gb {

// ---------------------------------------------------------------- WavEncoder

bool WavEncoder::open(const QString &path, int sampleRate, int channels, QString *error)
{
    m_writer = std::make_unique<WavFile::Writer>();
    if (!m_writer->open(path, sampleRate, channels, m_format, error)) {
        m_writer.reset();
        return false;
    }
    return true;
}

bool WavEncoder::write(const float *const *channels, int frames, QString *error)
{
    if (m_writer && m_writer->writeFrames(channels, frames))
        return true;
    if (error)
        *error = QObject::tr("Writing the WAVE file failed.");
    return false;
}

bool WavEncoder::finish(QString *error)
{
    if (!m_writer)
        return false;
    const bool ok = m_writer->close(error);
    m_writer.reset();
    return ok;
}

void WavEncoder::abort()
{
    m_writer.reset(); // the writer discards an unfinished file
}

// ---------------------------------------------------------------- AiffEncoder

namespace {
constexpr int kAiffHeaderSize = 54; // FORM(12) + COMM(8+18) + SSND(8+8)
}

QByteArray AiffEncoder::toExtended80(double value)
{
    QByteArray out(10, '\0');
    if (value <= 0.0 || !std::isfinite(value))
        return out;
    int exponent = 0;
    const double mantissa = std::frexp(value, &exponent); // value = mantissa * 2^exponent, mantissa in [0.5, 1)
    const auto biased = static_cast<quint16>(exponent - 1 + 16383);
    const auto bits = static_cast<quint64>(std::ldexp(mantissa, 64));
    qToBigEndian<quint16>(biased, out.data());
    qToBigEndian<quint64>(bits, out.data() + 2);
    return out;
}

QByteArray AiffEncoder::header() const
{
    const int bytesPerSample = m_bits / 8;
    const qint64 dataBytes = m_frames * m_channels * bytesPerSample;
    const qint64 pad = dataBytes & 1;

    QByteArray h;
    auto put32 = [&h](quint32 v) {
        char b[4];
        qToBigEndian<quint32>(v, b);
        h.append(b, 4);
    };
    auto put16 = [&h](quint16 v) {
        char b[2];
        qToBigEndian<quint16>(v, b);
        h.append(b, 2);
    };

    h.append("FORM", 4);
    put32(static_cast<quint32>(4 + (8 + 18) + (8 + 8 + dataBytes + pad)));
    h.append("AIFF", 4);
    h.append("COMM", 4);
    put32(18);
    put16(static_cast<quint16>(m_channels));
    put32(static_cast<quint32>(m_frames));
    put16(static_cast<quint16>(m_bits));
    h.append(toExtended80(m_sampleRate));
    h.append("SSND", 4);
    put32(static_cast<quint32>(8 + dataBytes));
    put32(0); // offset
    put32(0); // block size
    Q_ASSERT(h.size() == kAiffHeaderSize);
    return h;
}

bool AiffEncoder::open(const QString &path, int sampleRate, int channels, QString *error)
{
    m_sampleRate = sampleRate;
    m_channels = std::max(1, channels);
    m_frames = 0;
    m_file = std::make_unique<QSaveFile>(path);
    if (!m_file->open(QIODevice::WriteOnly)) {
        if (error)
            *error = QObject::tr("Cannot write \"%1\": %2").arg(path, m_file->errorString());
        m_file.reset();
        return false;
    }
    m_file->write(QByteArray(kAiffHeaderSize, '\0')); // patched in finish()
    return true;
}

bool AiffEncoder::write(const float *const *channels, int frames, QString *error)
{
    if (!m_file)
        return false;
    const int bytesPerSample = m_bits / 8;
    m_scratch.resize(static_cast<qsizetype>(frames) * m_channels * bytesPerSample);
    char *out = m_scratch.data();
    for (int f = 0; f < frames; ++f) {
        for (int c = 0; c < m_channels; ++c) {
            const float v = std::clamp(channels[c][f], -1.0f, 1.0f);
            if (m_bits == 16) {
                qToBigEndian<qint16>(static_cast<qint16>(std::lround(v * 32767.0f)), out);
            } else {
                const auto s = static_cast<int32_t>(std::lround(v * 8388607.0f));
                out[0] = static_cast<char>((s >> 16) & 0xFF);
                out[1] = static_cast<char>((s >> 8) & 0xFF);
                out[2] = static_cast<char>(s & 0xFF);
            }
            out += bytesPerSample;
        }
    }
    if (m_file->write(m_scratch) != m_scratch.size()) {
        if (error)
            *error = QObject::tr("Writing the AIFF file failed.");
        return false;
    }
    m_frames += frames;
    return true;
}

bool AiffEncoder::finish(QString *error)
{
    if (!m_file)
        return false;
    const qint64 dataBytes = m_frames * m_channels * (m_bits / 8);
    if (dataBytes + kAiffHeaderSize > std::numeric_limits<quint32>::max()) {
        if (error)
            *error = QObject::tr("The audio file would exceed the 4 GB AIFF limit.");
        abort();
        return false;
    }
    if (dataBytes & 1)
        m_file->write("\0", 1); // chunks are word aligned
    bool ok = m_file->seek(0) && m_file->write(header()) == kAiffHeaderSize;
    ok = ok && m_file->commit();
    if (!ok && error)
        *error = QObject::tr("Writing the AIFF file failed: %1").arg(m_file->errorString());
    if (!ok)
        m_file->cancelWriting();
    m_file.reset();
    return ok;
}

void AiffEncoder::abort()
{
    if (m_file) {
        m_file->cancelWriting();
        m_file.reset();
    }
}

} // namespace gb
