#include "ExportFormats.h"

#include "PcmEncoders.h"

#ifdef GB_HAVE_FFMPEG
#include "FfmpegEncoder.h"
#endif

#include <QObject>

#include <algorithm>
#include <array>

namespace gb::ExportFormats {

namespace {

/// Static description of one format plus how to build its encoder.
struct Entry
{
    ExportFormat info;
    const char *ffmpegCodec = nullptr;     ///< nullptr = built-in encoder
    const char *ffmpegContainer = nullptr;
    std::vector<int> bitRates;      ///< lossy: kbit/s per quality index
    std::vector<int> bitDepths;     ///< lossless: bits per quality index
};

QStringList kbps(const std::vector<int> &rates)
{
    QStringList list;
    for (int r : rates)
        list << QObject::tr("%1 kbit/s").arg(r);
    return list;
}

QStringList bits(const std::vector<int> &depths)
{
    QStringList list;
    for (int b : depths)
        list << (b == 32 ? QObject::tr("32-bit Float") : QObject::tr("%1-bit").arg(b));
    return list;
}

bool encoderAvailable(const char *codec)
{
#ifdef GB_HAVE_FFMPEG
    return FfmpegEncoder::isEncoderAvailable(codec);
#else
    Q_UNUSED(codec)
    return false;
#endif
}

const std::vector<Entry> &entries()
{
    static const std::vector<Entry> table = [] {
        std::vector<Entry> t;
        auto add = [&t](QString id, QString name, QString ext, bool lossless, const char *codec,
                        const char *container, std::vector<int> rates, std::vector<int> depths, int defaultQuality) {
            Entry e;
            e.info.id = std::move(id);
            e.info.name = std::move(name);
            e.info.extension = std::move(ext);
            e.info.lossless = lossless;
            e.info.qualities = lossless ? bits(depths) : kbps(rates);
            e.info.defaultQuality = defaultQuality;
            e.info.available = codec == nullptr || encoderAvailable(codec);
            e.ffmpegCodec = codec;
            e.ffmpegContainer = container;
            e.bitRates = std::move(rates);
            e.bitDepths = std::move(depths);
            t.push_back(std::move(e));
        };
        // id, display name, extension, lossless, ffmpeg codec, container, bit rates, bit depths, default
        add("wav", QObject::tr("WAV"), "wav", true, nullptr, nullptr, {}, {16, 24, 32}, 1);
        add("aiff", QObject::tr("AIFF"), "aiff", true, nullptr, nullptr, {}, {16, 24}, 1);
        add("flac", QObject::tr("FLAC"), "flac", true, "flac", "flac", {}, {16, 24}, 1);
        add("alac", QObject::tr("Apple Lossless (ALAC)"), "m4a", true, "alac", "ipod", {}, {16, 24}, 0);
        add("mp3", QObject::tr("MP3"), "mp3", false, "libmp3lame", "mp3", {128, 192, 256, 320}, {}, 3);
        add("aac", QObject::tr("AAC"), "m4a", false, "aac", "ipod", {128, 192, 256, 320}, {}, 2);
        add("ogg", QObject::tr("Ogg Vorbis"), "ogg", false, "libvorbis", "ogg", {128, 192, 256, 320}, {}, 1);
        add("opus", QObject::tr("Opus"), "opus", false, "libopus", "opus", {64, 96, 128, 192}, {}, 2);
        return t;
    }();
    return table;
}

const Entry *findEntry(const QString &id)
{
    for (const Entry &e : entries()) {
        if (e.info.id == id)
            return &e;
    }
    return nullptr;
}

} // namespace

const QList<ExportFormat> &all()
{
    static const QList<ExportFormat> list = [] {
        QList<ExportFormat> l;
        for (const Entry &e : entries())
            l.append(e.info);
        return l;
    }();
    return list;
}

const ExportFormat *find(const QString &id)
{
    const Entry *e = findEntry(id);
    return e ? &e->info : nullptr;
}

std::unique_ptr<AudioEncoder> createEncoder(const QString &id, int quality)
{
    const Entry *e = findEntry(id);
    if (!e || !e->info.available)
        return nullptr;
    quality = std::clamp(quality, 0, static_cast<int>(e->info.qualities.size()) - 1);

    if (id == QLatin1String("wav")) {
        static constexpr std::array formats{WavFile::SampleFormat::Pcm16, WavFile::SampleFormat::Pcm24,
                                            WavFile::SampleFormat::Float32};
        return std::make_unique<WavEncoder>(formats[static_cast<size_t>(quality)]);
    }
    if (id == QLatin1String("aiff"))
        return std::make_unique<AiffEncoder>(e->bitDepths[static_cast<size_t>(quality)]);

#ifdef GB_HAVE_FFMPEG
    FfmpegEncoder::Config config;
    config.codec = e->ffmpegCodec;
    config.container = e->ffmpegContainer;
    if (e->info.lossless)
        config.bitsPerSample = e->bitDepths[static_cast<size_t>(quality)];
    else
        config.bitRate = e->bitRates[static_cast<size_t>(quality)] * 1000;
    return std::make_unique<FfmpegEncoder>(config);
#else
    return nullptr;
#endif
}

} // namespace gb::ExportFormats
