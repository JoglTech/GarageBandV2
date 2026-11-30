#pragma once

#include <QString>

#include <cstdint>

namespace gb {

/// Strategy interface for writing rendered audio into a file format.
///
/// Usage: open() once, write() any number of times with planar float data
/// (one pointer per channel, values in [-1, 1]), then finish(). If anything fails,
/// or the export is cancelled, call abort(): it removes the partial file.
class AudioEncoder
{
public:
    virtual ~AudioEncoder() = default;

    virtual bool open(const QString &path, int sampleRate, int channels, QString *error) = 0;
    virtual bool write(const float *const *channels, int frames, QString *error) = 0;
    virtual bool finish(QString *error) = 0;
    virtual void abort() = 0;
};

} // namespace gb
