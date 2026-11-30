#include "FfmpegEncoder.h"

#include <QFile>
#include <QObject>

#include <algorithm>
#include <vector>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/audio_fifo.h>
#include <libavutil/channel_layout.h>
#include <libavutil/samplefmt.h>
#include <libswresample/swresample.h>
}

namespace gb {

namespace {

QString avErrorString(int code)
{
    char buffer[AV_ERROR_MAX_STRING_SIZE] = {};
    av_strerror(code, buffer, sizeof(buffer));
    return QString::fromUtf8(buffer);
}

void setError(QString *error, const QString &message)
{
    if (error)
        *error = message;
}

std::vector<AVSampleFormat> supportedSampleFormats(const AVCodec *codec, const AVCodecContext *ctx)
{
    std::vector<AVSampleFormat> result;
#if LIBAVCODEC_VERSION_INT >= AV_VERSION_INT(61, 13, 100)
    const void *configs = nullptr;
    int count = 0;
    if (avcodec_get_supported_config(ctx, codec, AV_CODEC_CONFIG_SAMPLE_FORMAT, 0, &configs, &count) >= 0 && configs) {
        const auto *formats = static_cast<const AVSampleFormat *>(configs);
        result.assign(formats, formats + count);
    }
#else
    Q_UNUSED(ctx)
    for (const AVSampleFormat *f = codec->sample_fmts; f && *f != AV_SAMPLE_FMT_NONE; ++f)
        result.push_back(*f);
#endif
    return result; // empty = unrestricted
}

std::vector<int> supportedSampleRates(const AVCodec *codec, const AVCodecContext *ctx)
{
    std::vector<int> result;
#if LIBAVCODEC_VERSION_INT >= AV_VERSION_INT(61, 13, 100)
    const void *configs = nullptr;
    int count = 0;
    if (avcodec_get_supported_config(ctx, codec, AV_CODEC_CONFIG_SAMPLE_RATE, 0, &configs, &count) >= 0 && configs) {
        const auto *rates = static_cast<const int *>(configs);
        result.assign(rates, rates + count);
    }
#else
    Q_UNUSED(ctx)
    for (const int *r = codec->supported_samplerates; r && *r != 0; ++r)
        result.push_back(*r);
#endif
    return result; // empty = unrestricted
}

AVSampleFormat chooseSampleFormat(const std::vector<AVSampleFormat> &supported, int bitsPerSample)
{
    std::vector<AVSampleFormat> wanted;
    if (bitsPerSample == 24)
        wanted = {AV_SAMPLE_FMT_S32, AV_SAMPLE_FMT_S32P};
    else if (bitsPerSample == 16)
        wanted = {AV_SAMPLE_FMT_S16, AV_SAMPLE_FMT_S16P};
    else
        wanted = {AV_SAMPLE_FMT_FLTP, AV_SAMPLE_FMT_FLT, AV_SAMPLE_FMT_S16P, AV_SAMPLE_FMT_S16, AV_SAMPLE_FMT_S32P,
                  AV_SAMPLE_FMT_S32};
    if (supported.empty())
        return wanted.front();
    for (AVSampleFormat f : wanted) {
        if (std::find(supported.begin(), supported.end(), f) != supported.end())
            return f;
    }
    return supported.front();
}

int chooseSampleRate(const std::vector<int> &supported, int wanted)
{
    if (supported.empty() || std::find(supported.begin(), supported.end(), wanted) != supported.end())
        return wanted;
    int best = 0;
    for (int r : supported) {
        if (r >= wanted && (best == 0 || r < best))
            best = r;
    }
    return best != 0 ? best : *std::max_element(supported.begin(), supported.end());
}

} // namespace

struct FfmpegEncoder::Impl
{
    Config config;
    QString path;
    AVFormatContext *format = nullptr;
    AVCodecContext *codec = nullptr;
    AVStream *stream = nullptr;
    SwrContext *resampler = nullptr;
    AVAudioFifo *fifo = nullptr;
    AVPacket *packet = nullptr;
    AVFrame *frame = nullptr;
    uint8_t **convert = nullptr;
    int convertCapacity = 0;
    int frameSize = 1024;
    bool smallLastFrame = true;
    int64_t pts = 0;
    bool headerWritten = false;
    bool fileOpen = false;

    void release()
    {
        if (convert) {
            av_freep(&convert[0]);
            av_freep(&convert);
        }
        convertCapacity = 0;
        av_frame_free(&frame);
        av_packet_free(&packet);
        if (fifo) {
            av_audio_fifo_free(fifo);
            fifo = nullptr;
        }
        swr_free(&resampler);
        avcodec_free_context(&codec);
        if (format) {
            if (fileOpen)
                avio_closep(&format->pb);
            avformat_free_context(format);
            format = nullptr;
        }
        fileOpen = false;
        headerWritten = false;
        stream = nullptr;
    }

    bool ensureConvertCapacity(int samples, QString *error)
    {
        if (samples <= convertCapacity)
            return true;
        if (convert) {
            av_freep(&convert[0]);
            av_freep(&convert);
        }
        int lineSize = 0;
        const int ret = av_samples_alloc_array_and_samples(&convert, &lineSize, codec->ch_layout.nb_channels, samples,
                                                           codec->sample_fmt, 0);
        if (ret < 0) {
            convert = nullptr;
            convertCapacity = 0;
            setError(error, QObject::tr("Out of memory while encoding (%1).").arg(avErrorString(ret)));
            return false;
        }
        convertCapacity = samples;
        return true;
    }

    bool sendFrame(AVFrame *f, QString *error)
    {
        int ret = avcodec_send_frame(codec, f);
        if (ret < 0) {
            setError(error, QObject::tr("Encoding failed: %1").arg(avErrorString(ret)));
            return false;
        }
        while (true) {
            ret = avcodec_receive_packet(codec, packet);
            if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF)
                return true;
            if (ret < 0) {
                setError(error, QObject::tr("Encoding failed: %1").arg(avErrorString(ret)));
                return false;
            }
            av_packet_rescale_ts(packet, codec->time_base, stream->time_base);
            packet->stream_index = stream->index;
            ret = av_interleaved_write_frame(format, packet);
            if (ret < 0) {
                setError(error, QObject::tr("Writing the file failed: %1").arg(avErrorString(ret)));
                return false;
            }
        }
    }

    /// Encodes @p take samples from the FIFO (padded with silence if the codec needs full frames).
    bool encodeFromFifo(int take, QString *error)
    {
        const int samples = (take < frameSize && !smallLastFrame) ? frameSize : take;
        av_frame_unref(frame);
        frame->nb_samples = samples;
        frame->format = codec->sample_fmt;
        frame->sample_rate = codec->sample_rate;
        if (av_channel_layout_copy(&frame->ch_layout, &codec->ch_layout) < 0 || av_frame_get_buffer(frame, 0) < 0) {
            setError(error, QObject::tr("Out of memory while encoding."));
            return false;
        }
        if (av_audio_fifo_read(fifo, reinterpret_cast<void **>(frame->extended_data), take) < take) {
            setError(error, QObject::tr("Internal encoder buffer error."));
            return false;
        }
        if (samples > take)
            av_samples_set_silence(frame->extended_data, take, samples - take, codec->ch_layout.nb_channels,
                                   codec->sample_fmt);
        frame->pts = pts;
        pts += samples;
        return sendFrame(frame, error);
    }

    bool pushConverted(int samples, QString *error)
    {
        if (samples <= 0)
            return true;
        if (av_audio_fifo_write(fifo, reinterpret_cast<void **>(convert), samples) < samples) {
            setError(error, QObject::tr("Out of memory while encoding."));
            return false;
        }
        while (av_audio_fifo_size(fifo) >= frameSize) {
            if (!encodeFromFifo(frameSize, error))
                return false;
        }
        return true;
    }
};

FfmpegEncoder::FfmpegEncoder(const Config &config)
    : d(std::make_unique<Impl>())
{
    d->config = config;
}

FfmpegEncoder::~FfmpegEncoder()
{
    if (d->format)
        abort();
}

bool FfmpegEncoder::isEncoderAvailable(const char *codecName)
{
    return avcodec_find_encoder_by_name(codecName) != nullptr;
}

bool FfmpegEncoder::open(const QString &path, int sampleRate, int channels, QString *error)
{
    d->release();
    d->path = path;
    d->pts = 0;
    const QByteArray utf8Path = path.toUtf8();

    const AVCodec *encoder = avcodec_find_encoder_by_name(d->config.codec);
    if (!encoder) {
        setError(error, QObject::tr("The encoder \"%1\" is not available in this build.")
                            .arg(QString::fromLatin1(d->config.codec)));
        return false;
    }

    int ret = avformat_alloc_output_context2(&d->format, nullptr, d->config.container, utf8Path.constData());
    if (ret < 0 || !d->format) {
        setError(error, QObject::tr("Cannot create the output container: %1").arg(avErrorString(ret)));
        d->release();
        return false;
    }

    d->stream = avformat_new_stream(d->format, nullptr);
    d->codec = avcodec_alloc_context3(encoder);
    if (!d->stream || !d->codec) {
        setError(error, QObject::tr("Out of memory while preparing the encoder."));
        d->release();
        return false;
    }

    d->codec->sample_fmt = chooseSampleFormat(supportedSampleFormats(encoder, d->codec), d->config.bitsPerSample);
    d->codec->sample_rate = chooseSampleRate(supportedSampleRates(encoder, d->codec), sampleRate);
    av_channel_layout_default(&d->codec->ch_layout, channels);
    if (d->config.bitRate > 0)
        d->codec->bit_rate = d->config.bitRate;
    if (d->config.bitsPerSample > 0)
        d->codec->bits_per_raw_sample = d->config.bitsPerSample;
    d->codec->time_base = AVRational{1, d->codec->sample_rate};
    if (d->format->oformat->flags & AVFMT_GLOBALHEADER)
        d->codec->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;

    ret = avcodec_open2(d->codec, encoder, nullptr);
    if (ret < 0) {
        setError(error, QObject::tr("Cannot open the %1 encoder: %2")
                            .arg(QString::fromLatin1(d->config.codec), avErrorString(ret)));
        d->release();
        return false;
    }

    const bool variable = encoder->capabilities & AV_CODEC_CAP_VARIABLE_FRAME_SIZE;
    d->frameSize = (variable || d->codec->frame_size <= 0) ? 1024 : d->codec->frame_size;
    d->smallLastFrame = variable || (encoder->capabilities & AV_CODEC_CAP_SMALL_LAST_FRAME);

    ret = avcodec_parameters_from_context(d->stream->codecpar, d->codec);
    d->stream->time_base = d->codec->time_base;
    if (ret < 0) {
        setError(error, QObject::tr("Cannot configure the output stream: %1").arg(avErrorString(ret)));
        d->release();
        return false;
    }

    if (!(d->format->oformat->flags & AVFMT_NOFILE)) {
        ret = avio_open(&d->format->pb, utf8Path.constData(), AVIO_FLAG_WRITE);
        if (ret < 0) {
            setError(error, QObject::tr("Cannot write \"%1\": %2").arg(path, avErrorString(ret)));
            d->release();
            return false;
        }
        d->fileOpen = true;
    }

    ret = avformat_write_header(d->format, nullptr);
    if (ret < 0) {
        setError(error, QObject::tr("Cannot write the file header: %1").arg(avErrorString(ret)));
        abort();
        return false;
    }
    d->headerWritten = true;

    AVChannelLayout inputLayout;
    av_channel_layout_default(&inputLayout, channels);
    ret = swr_alloc_set_opts2(&d->resampler, &d->codec->ch_layout, d->codec->sample_fmt, d->codec->sample_rate,
                              &inputLayout, AV_SAMPLE_FMT_FLTP, sampleRate, 0, nullptr);
    av_channel_layout_uninit(&inputLayout);
    if (ret < 0 || swr_init(d->resampler) < 0) {
        setError(error, QObject::tr("Cannot initialise the sample converter."));
        abort();
        return false;
    }

    d->fifo = av_audio_fifo_alloc(d->codec->sample_fmt, d->codec->ch_layout.nb_channels, d->frameSize);
    d->frame = av_frame_alloc();
    d->packet = av_packet_alloc();
    if (!d->fifo || !d->frame || !d->packet) {
        setError(error, QObject::tr("Out of memory while preparing the encoder."));
        abort();
        return false;
    }
    return true;
}

bool FfmpegEncoder::write(const float *const *channels, int frames, QString *error)
{
    if (!d->headerWritten || frames <= 0)
        return d->headerWritten;
    const int capacity = swr_get_out_samples(d->resampler, frames);
    if (capacity < 0 || !d->ensureConvertCapacity(std::max(capacity, 1), error))
        return false;
    const int converted = swr_convert(d->resampler, d->convert, d->convertCapacity,
                                      reinterpret_cast<const uint8_t **>(const_cast<const float **>(channels)), frames);
    if (converted < 0) {
        setError(error, QObject::tr("Sample conversion failed: %1").arg(avErrorString(converted)));
        return false;
    }
    return d->pushConverted(converted, error);
}

bool FfmpegEncoder::finish(QString *error)
{
    if (!d->headerWritten)
        return false;

    // Drain the resampler.
    while (true) {
        if (!d->ensureConvertCapacity(std::max(d->convertCapacity, 4096), error))
            return false;
        const int converted = swr_convert(d->resampler, d->convert, d->convertCapacity, nullptr, 0);
        if (converted < 0) {
            setError(error, QObject::tr("Sample conversion failed: %1").arg(avErrorString(converted)));
            return false;
        }
        if (converted == 0)
            break;
        if (!d->pushConverted(converted, error))
            return false;
    }

    // Remaining samples, then flush the encoder.
    while (av_audio_fifo_size(d->fifo) > 0) {
        if (!d->encodeFromFifo(std::min(av_audio_fifo_size(d->fifo), d->frameSize), error))
            return false;
    }
    if (!d->sendFrame(nullptr, error))
        return false;

    const int ret = av_write_trailer(d->format);
    if (ret < 0) {
        setError(error, QObject::tr("Writing the file failed: %1").arg(avErrorString(ret)));
        abort();
        return false;
    }
    d->release();
    return true;
}

void FfmpegEncoder::abort()
{
    const bool hadFile = d->fileOpen;
    d->release();
    if (hadFile && !d->path.isEmpty())
        QFile::remove(d->path);
}

} // namespace gb
