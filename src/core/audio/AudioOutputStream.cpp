#include "AudioOutputStream.h"

#include "AudioRenderer.h"
#include "SampleConversion.h"

#include <algorithm>

namespace gb {

AudioOutputStream::AudioOutputStream(AudioRenderer &renderer, const QAudioFormat &format, QObject *parent)
    : QIODevice(parent)
    , m_renderer(renderer)
    , m_format(format)
    , m_left(AudioRenderer::kMaxBlock)
    , m_right(AudioRenderer::kMaxBlock)
{
}

qint64 AudioOutputStream::bytesAvailable() const
{
    // An endless generator: always report plenty of data.
    return m_format.bytesForFrames(AudioRenderer::kMaxBlock * 16) + QIODevice::bytesAvailable();
}

qint64 AudioOutputStream::readData(char *data, qint64 maxSize)
{
    const int bytesPerFrame = m_format.bytesPerFrame();
    if (bytesPerFrame <= 0)
        return 0;

    const qint64 frames = maxSize / bytesPerFrame;
    qint64 done = 0;
    while (done < frames) {
        const int n = static_cast<int>(std::min<qint64>(AudioRenderer::kMaxBlock, frames - done));
        m_renderer.process(m_left.data(), m_right.data(), n);
        SampleConversion::writeInterleaved(m_left.data(), m_right.data(), n, m_format,
                                           data + done * bytesPerFrame);
        done += n;
    }
    return frames * bytesPerFrame;
}

qint64 AudioOutputStream::writeData(const char *, qint64)
{
    return -1; // read-only device
}

} // namespace gb
