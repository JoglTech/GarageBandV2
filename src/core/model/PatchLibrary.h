#pragma once

#include "dsp/ChannelPreset.h"

#include <QList>
#include <QString>

#include <optional>

namespace gb {

/// Built-in channel-strip patches, grouped in categories (the "Library").
/// Each patch is a prototype ChannelPreset that is copied onto a track.
class PatchLibrary
{
public:
    struct Patch
    {
        QString name;
        ChannelPreset preset;
    };

    struct Category
    {
        QString name;
        QList<Patch> patches;
    };

    static const PatchLibrary &instance();

    const QList<Category> &categories() const { return m_categories; }
    std::optional<Patch> findPatch(const QString &name) const;

private:
    PatchLibrary();
    QList<Category> m_categories;
};

} // namespace gb
