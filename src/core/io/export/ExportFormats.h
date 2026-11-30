#pragma once

#include "AudioEncoder.h"

#include <QList>
#include <QString>
#include <QStringList>

#include <memory>

namespace gb {

/// Describes one export format and its quality choices.
struct ExportFormat
{
    QString id;           ///< stable key, e.g. "mp3"
    QString name;         ///< display name, e.g. "MP3"
    QString extension;    ///< without dot, e.g. "mp3"
    QStringList qualities; ///< display names of the quality options
    int defaultQuality = 0;
    bool lossless = false;
    bool available = false; ///< false if the encoder is missing in this build
};

/// Registry and factory of all export formats (Factory pattern).
namespace ExportFormats {

/// All formats in display order; unavailable ones are included (with available == false).
const QList<ExportFormat> &all();

/// The format with @p id, or nullptr.
const ExportFormat *find(const QString &id);

/// Creates an encoder for @p id and quality index @p quality (clamped).
/// Returns nullptr if the format is unknown or unavailable.
std::unique_ptr<AudioEncoder> createEncoder(const QString &id, int quality);

} // namespace ExportFormats
} // namespace gb
