#pragma once

#include "AudioClip.h"

#include <QString>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

namespace gb {

/// A region places a window of an AudioClip on the timeline of a track.
/// Value type: copying a region is cheap (the clip is shared).
///
///   timeline:  |----start----[=========length=========]
///   clip:            [--offset--[=========length=========]----]
struct AudioRegion
{
    QString id;
    QString name;
    AudioClipPtr clip;
    int64_t start = 0;  ///< Position on the timeline (project samples).
    int64_t offset = 0; ///< First clip frame that is audible.
    int64_t length = 0; ///< Number of audible frames.
    float gain = 1.0f;     ///< linear region gain
    int64_t fadeIn = 0;    ///< fade-in length (frames from the region start)
    int64_t fadeOut = 0;   ///< fade-out length (frames before the region end)

    int64_t end() const { return start + length; }
    bool isValid() const;
    bool contains(int64_t sample) const { return sample >= start && sample < end(); }
    bool overlaps(int64_t from, int64_t to) const { return start < to && end() > from; }

    /// Keeps the fades inside the region (fadeIn + fadeOut <= length).
    void clampFades();

    bool operator==(const AudioRegion &) const = default;

    static QString createId();
};

/// Smooth S-shaped fade curve: 0 at t = 0, 1 at t = 1.
inline float fadeCurve(double t)
{
    t = std::clamp(t, 0.0, 1.0);
    return static_cast<float>(0.5 - 0.5 * std::cos(std::numbers::pi * t));
}

/// Amplitude factor of the fades at frame @p rel (0-based inside a region of @p length frames).
inline float fadeEnvelope(int64_t rel, int64_t length, int64_t fadeIn, int64_t fadeOut)
{
    float g = 1.0f;
    if (fadeIn > 0 && rel < fadeIn)
        g *= fadeCurve(static_cast<double>(rel) / static_cast<double>(fadeIn));
    const int64_t remaining = length - 1 - rel;
    if (fadeOut > 0 && remaining < fadeOut)
        g *= fadeCurve(static_cast<double>(remaining) / static_cast<double>(fadeOut));
    return g;
}

using RegionList = std::vector<AudioRegion>;

/// Pure functions implementing all region editing rules. They never touch the
/// project directly, which makes them trivially testable and lets the undo
/// commands simply swap "before" and "after" region lists.
namespace RegionOps {

constexpr int64_t kMinimumLength = 64;

/// Index of the region with @p id or -1.
int indexOf(const RegionList &regions, const QString &id);

/// Sorts regions by start position (stable).
void sort(RegionList &regions);

/// Splits @p region at timeline position @p at. Returns nothing if @p at is not
/// strictly inside the region (respecting kMinimumLength on both sides).
std::optional<std::pair<AudioRegion, AudioRegion>> split(const AudioRegion &region, int64_t at);

/// Moves the left edge to @p newStart, keeping the audio anchored on the timeline.
AudioRegion trimStart(const AudioRegion &region, int64_t newStart);

/// Moves the right edge to @p newEnd.
AudioRegion trimEnd(const AudioRegion &region, int64_t newEnd);

/// Inserts @p region and, like GarageBand, lets it overwrite whatever lies underneath
/// (overlapped regions are shortened, split or removed). Result is sorted.
void placeWithOverwrite(RegionList &regions, const AudioRegion &region);

/// Sets the fade lengths (clamped to the region).
AudioRegion withFadeIn(const AudioRegion &region, int64_t frames);
AudioRegion withFadeOut(const AudioRegion &region, int64_t frames);

/// Removes the region with @p id. Returns false if it does not exist.
bool remove(RegionList &regions, const QString &id);

} // namespace RegionOps
} // namespace gb
