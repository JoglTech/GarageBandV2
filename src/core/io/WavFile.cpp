#include "WavFile.h"

#include <QFile>
#include <QSaveFile>
#include <QtEndian>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace gb::WavFile {

namespace {

constexpr uint16_t kFormatPcm = 1;
constexpr uint16_t kFormatFloat = 3;
constexpr uint16_t kFormatExtensible = 0xFFFE;

void setError(QString *error, const QString &message)
{
    if (error)
        *error = message;
}

bool readExact(QFile &file, void *data, qint64 size)
{
    return file.read(static_cast<char *>(data), size) == size;
}

uint32_t le32(const char *p)
{
    return qFromLittleEndian<quint32>(p);
}

uint16_t le16(const char *p)
{
    return qFromLittleEndian<quint16>(p);
}

float decodeSample(const unsigned char *p, uint16_t format, int bits)
{
    if (format == kFormatFloat) {
        if (bits == 32) {
            const quint32 raw = qFromLittleEndian<quint32>(p);
            float f;
            std::memcpy(&f, &raw, 4);
            return std::isfinite(f) ? f : 0.0f;
        }
        const quint64 raw = qFromLittleEndian<quint64>(p);
        double d;
        std::memcpy(&d, &raw, 8);
        return std::isfinite(d) ? static_cast<float>(d) : 0.0f;
    }
    switch (bits) {
    case 8:
        return (static_cast<float>(p[0]) - 128.0f) / 128.0f;
    case 16:
        return static_cast<float>(qFromLittleEndian<qint16>(p)) / 32768.0f;
    case 24: {
        int32_t v = static_cast<int32_t>(p[0]) | (static_cast<int32_t>(p[1]) << 8) | (static_cast<int32_t>(p[2]) << 16);
        if (v & 0x800000)
            v |= ~0xFFFFFF; // sign extend
        return static_cast<float>(v) / 8388608.0f;
    }
    case 32:
        return static_cast<float>(static_cast<double>(qFromLittleEndian<qint32>(p)) / 2147483648.0);
    default:
        return 0.0f;
    }
}

int bytesPerSample(SampleFormat f)
{
    switch (f) {
    case SampleFormat::Float32:
        return 4;
    case SampleFormat::Pcm16:
        return 2;
    case SampleFormat::Pcm24:
        return 3;
    }
    return 4;
}

void encodeSample(float value, SampleFormat format, char *out)
{
    switch (format) {
    case SampleFormat::Float32: {
        quint32 raw;
        std::memcpy(&raw, &value, 4);
        qToLittleEndian<quint32>(raw, out);
        break;
    }
    case SampleFormat::Pcm16: {
        const auto v = static_cast<qint16>(std::lround(std::clamp(value, -1.0f, 1.0f) * 32767.0f));
        qToLittleEndian<qint16>(v, out);
        break;
    }
    case SampleFormat::Pcm24: {
        const auto v = static_cast<int32_t>(std::lround(std::clamp(value, -1.0f, 1.0f) * 8388607.0f));
        out[0] = static_cast<char>(v & 0xFF);
        out[1] = static_cast<char>((v >> 8) & 0xFF);
        out[2] = static_cast<char>((v >> 16) & 0xFF);
        break;
    }
    }
}

} // namespace

std::optional<Data> read(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        setError(error, QObject::tr("Cannot open \"%1\": %2").arg(path, file.errorString()));
        return std::nullopt;
    }

    char header[12];
    if (!readExact(file, header, 12) || std::memcmp(header, "RIFF", 4) != 0 || std::memcmp(header + 8, "WAVE", 4) != 0) {
        setError(error, QObject::tr("\"%1\" is not a WAVE file.").arg(path));
        return std::nullopt;
    }

    uint16_t formatTag = 0;
    int channels = 0;
    int sampleRate = 0;
    int bits = 0;
    int blockAlign = 0;
    bool haveFormat = false;

    while (!file.atEnd()) {
        char chunkHeader[8];
        if (!readExact(file, chunkHeader, 8))
            break;
        const uint32_t chunkSize = le32(chunkHeader + 4);
        const qint64 chunkStart = file.pos();

        if (std::memcmp(chunkHeader, "fmt ", 4) == 0) {
            if (chunkSize < 16) {
                setError(error, QObject::tr("Corrupt format chunk in \"%1\".").arg(path));
                return std::nullopt;
            }
            QByteArray fmt = file.read(chunkSize);
            if (fmt.size() < 16) {
                setError(error, QObject::tr("Corrupt format chunk in \"%1\".").arg(path));
                return std::nullopt;
            }
            formatTag = le16(fmt.constData());
            channels = le16(fmt.constData() + 2);
            sampleRate = static_cast<int>(le32(fmt.constData() + 4));
            blockAlign = le16(fmt.constData() + 12);
            bits = le16(fmt.constData() + 14);
            if (formatTag == kFormatExtensible && fmt.size() >= 26)
                formatTag = le16(fmt.constData() + 24); // first two bytes of the sub-format GUID
            haveFormat = true;
        } else if (std::memcmp(chunkHeader, "data", 4) == 0) {
            if (!haveFormat) {
                setError(error, QObject::tr("\"%1\" has no format chunk before its data.").arg(path));
                return std::nullopt;
            }
            const bool supported = (formatTag == kFormatPcm && (bits == 8 || bits == 16 || bits == 24 || bits == 32))
                                   || (formatTag == kFormatFloat && (bits == 32 || bits == 64));
            if (!supported || channels <= 0 || sampleRate <= 0 || blockAlign < channels * (bits / 8)) {
                setError(error, QObject::tr("Unsupported WAVE encoding in \"%1\".").arg(path));
                return std::nullopt;
            }

            // Some writers put 0 or 0xFFFFFFFF as size for streamed files: clamp to file size.
            const qint64 available = file.size() - chunkStart;
            const qint64 dataBytes = std::min<qint64>(chunkSize, available);
            const qint64 frames = dataBytes / blockAlign;

            Data data;
            data.sampleRate = sampleRate;
            data.channels.assign(static_cast<size_t>(channels), std::vector<float>(static_cast<size_t>(frames)));

            const int sampleBytes = bits / 8;
            constexpr qint64 kFramesPerRead = 16384;
            QByteArray buffer;
            for (qint64 done = 0; done < frames;) {
                const qint64 n = std::min(kFramesPerRead, frames - done);
                buffer = file.read(n * blockAlign);
                if (buffer.size() != n * blockAlign) {
                    setError(error, QObject::tr("Unexpected end of file in \"%1\".").arg(path));
                    return std::nullopt;
                }
                const auto *bytes = reinterpret_cast<const unsigned char *>(buffer.constData());
                for (qint64 f = 0; f < n; ++f) {
                    for (int c = 0; c < channels; ++c) {
                        data.channels[static_cast<size_t>(c)][static_cast<size_t>(done + f)]
                            = decodeSample(bytes + f * blockAlign + c * sampleBytes, formatTag, bits);
                    }
                }
                done += n;
            }
            return data;
        }

        // Skip to next chunk (chunks are word aligned).
        const qint64 next = chunkStart + chunkSize + (chunkSize & 1);
        if (next > file.size() || !file.seek(next))
            break;
    }

    setError(error, QObject::tr("\"%1\" contains no audio data.").arg(path));
    return std::nullopt;
}

// ---------------------------------------------------------------- Writer

struct Writer::Impl
{
    QSaveFile file;
    SampleFormat format = SampleFormat::Float32;
    int channels = 0;
    int sampleRate = 0;
    int64_t frames = 0;
    QByteArray scratch;
};

Writer::~Writer()
{
    if (d) {
        d->file.cancelWriting();
        delete d;
    }
}

bool Writer::isOpen() const
{
    return d != nullptr;
}

bool Writer::open(const QString &path, int sampleRate, int channels, SampleFormat format, QString *error)
{
    if (d) {
        setError(error, QObject::tr("Writer is already open."));
        return false;
    }
    if (channels <= 0 || sampleRate <= 0) {
        setError(error, QObject::tr("Invalid audio format for \"%1\".").arg(path));
        return false;
    }
    d = new Impl;
    d->file.setFileName(path);
    d->format = format;
    d->channels = channels;
    d->sampleRate = sampleRate;
    if (!d->file.open(QIODevice::WriteOnly)) {
        setError(error, QObject::tr("Cannot write \"%1\": %2").arg(path, d->file.errorString()));
        delete d;
        d = nullptr;
        return false;
    }
    // Placeholder header, patched in close().
    const QByteArray placeholder(format == SampleFormat::Float32 ? 58 : 44, '\0');
    d->file.write(placeholder);
    return true;
}

bool Writer::writeFrames(const float *const *channels, int64_t frames)
{
    if (!d || frames <= 0)
        return d != nullptr;
    const int bps = bytesPerSample(d->format);
    d->scratch.resize(static_cast<qsizetype>(frames * bps * d->channels));
    char *out = d->scratch.data();
    for (int64_t f = 0; f < frames; ++f) {
        for (int c = 0; c < d->channels; ++c) {
            encodeSample(channels[c][f], d->format, out);
            out += bps;
        }
    }
    if (d->file.write(d->scratch) != d->scratch.size())
        return false;
    d->frames += frames;
    return true;
}

bool Writer::close(QString *error)
{
    if (!d)
        return false;

    const int bps = bytesPerSample(d->format);
    const bool isFloat = d->format == SampleFormat::Float32;
    const qint64 dataBytes = d->frames * bps * d->channels;
    if (dataBytes + 58 > std::numeric_limits<quint32>::max()) {
        setError(error, QObject::tr("The audio file would exceed the 4 GB WAVE limit."));
        d->file.cancelWriting();
        delete d;
        d = nullptr;
        return false;
    }

    QByteArray h;
    auto put32 = [&h](quint32 v) {
        char b[4];
        qToLittleEndian<quint32>(v, b);
        h.append(b, 4);
    };
    auto put16 = [&h](quint16 v) {
        char b[2];
        qToLittleEndian<quint16>(v, b);
        h.append(b, 2);
    };

    const quint32 fmtSize = isFloat ? 18 : 16;
    const quint32 factSize = isFloat ? 12 : 0; // "fact" chunk incl. header
    h.append("RIFF", 4);
    put32(static_cast<quint32>(4 + 8 + fmtSize + factSize + 8 + dataBytes));
    h.append("WAVE", 4);
    h.append("fmt ", 4);
    put32(fmtSize);
    put16(isFloat ? kFormatFloat : kFormatPcm);
    put16(static_cast<quint16>(d->channels));
    put32(static_cast<quint32>(d->sampleRate));
    put32(static_cast<quint32>(d->sampleRate * bps * d->channels));
    put16(static_cast<quint16>(bps * d->channels));
    put16(static_cast<quint16>(bps * 8));
    if (isFloat) {
        put16(0); // cbSize
        h.append("fact", 4);
        put32(4);
        put32(static_cast<quint32>(d->frames));
    }
    h.append("data", 4);
    put32(static_cast<quint32>(dataBytes));
    Q_ASSERT(h.size() == (isFloat ? 58 : 44));

    bool ok = d->file.seek(0) && d->file.write(h) == h.size();
    if (ok)
        ok = d->file.commit();
    else
        d->file.cancelWriting();
    if (!ok)
        setError(error, QObject::tr("Writing \"%1\" failed: %2").arg(d->file.fileName(), d->file.errorString()));
    delete d;
    d = nullptr;
    return ok;
}

bool write(const QString &path, int sampleRate, const std::vector<std::vector<float>> &channels,
           SampleFormat format, QString *error)
{
    if (channels.empty()) {
        setError(error, QObject::tr("No audio to write."));
        return false;
    }
    Writer writer;
    if (!writer.open(path, sampleRate, static_cast<int>(channels.size()), format, error))
        return false;

    size_t frames = channels.front().size();
    for (const auto &c : channels)
        frames = std::min(frames, c.size());

    std::vector<const float *> ptrs(channels.size());
    constexpr size_t kChunk = 65536;
    for (size_t done = 0; done < frames; done += kChunk) {
        const size_t n = std::min(kChunk, frames - done);
        for (size_t c = 0; c < channels.size(); ++c)
            ptrs[c] = channels[c].data() + done;
        if (!writer.writeFrames(ptrs.data(), static_cast<int64_t>(n))) {
            setError(error, QObject::tr("Writing \"%1\" failed.").arg(path));
            return false;
        }
    }
    return writer.close(error);
}

} // namespace gb::WavFile
