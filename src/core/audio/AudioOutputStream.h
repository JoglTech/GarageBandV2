#pragma once

#include <QAudioFormat>
#include <QIODevice>

#include <vector>

namespace gb {

class AudioRenderer;

/// Pull-mode QIODevice adapter: QAudioSink reads from it, it asks the renderer
/// for planar float audio and converts it to the device format.
class AudioOutputStream : public QIODevice
{
    Q_OBJECT

public:
    AudioOutputStream(AudioRenderer &renderer, const QAudioFormat &format, QObject *parent = nullptr);

    bool isSequential() const override { return true; }
    qint64 bytesAvailable() const override;

protected:
    qint64 readData(char *data, qint64 maxSize) override;
    qint64 writeData(const char *data, qint64 maxSize) override;

private:
    AudioRenderer &m_renderer;
    QAudioFormat m_format;
    std::vector<float> m_left;
    std::vector<float> m_right;
};

} // namespace gb
