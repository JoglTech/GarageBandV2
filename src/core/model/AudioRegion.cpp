#include "AudioRegion.h"

#include <QUuid>

#include <algorithm>

namespace gb {

bool AudioRegion::isValid() const
{
    return clip && length > 0 && offset >= 0 && start >= 0 && offset + length <= clip->frameCount() && fadeIn >= 0
           && fadeOut >= 0 && fadeIn + fadeOut <= length;
}

void AudioRegion::clampFades()
{
    fadeIn = std::clamp<int64_t>(fadeIn, 0, std::max<int64_t>(0, length));
    fadeOut = std::clamp<int64_t>(fadeOut, 0, std::max<int64_t>(0, length - fadeIn));
}

QString AudioRegion::createId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

namespace RegionOps {

int indexOf(const RegionList &regions, const QString &id)
{
    for (size_t i = 0; i < regions.size(); ++i) {
        if (regions[i].id == id)
            return static_cast<int>(i);
    }
    return -1;
}

void sort(RegionList &regions)
{
    std::stable_sort(regions.begin(), regions.end(),
                     [](const AudioRegion &a, const AudioRegion &b) { return a.start < b.start; });
}

std::optional<std::pair<AudioRegion, AudioRegion>> split(const AudioRegion &region, int64_t at)
{
    if (at - region.start < kMinimumLength || region.end() - at < kMinimumLength)
        return std::nullopt;

    AudioRegion left = region;
    left.length = at - region.start;
    left.fadeOut = 0; // the cut edges get no fade
    left.clampFades();

    AudioRegion right = region;
    right.id = AudioRegion::createId();
    right.start = at;
    right.offset = region.offset + left.length;
    right.length = region.length - left.length;
    right.fadeIn = 0;
    right.clampFades();

    return std::make_pair(left, right);
}

AudioRegion trimStart(const AudioRegion &region, int64_t newStart)
{
    // The left edge can move back at most to the first frame of the clip and never
    // below timeline position 0; forward it must leave kMinimumLength frames.
    const int64_t earliest = std::max<int64_t>(0, region.start - region.offset);
    const int64_t latest = region.end() - kMinimumLength;
    newStart = std::clamp(newStart, earliest, std::max(earliest, latest));

    AudioRegion result = region;
    const int64_t delta = newStart - region.start;
    result.start = newStart;
    result.offset = region.offset + delta;
    result.length = region.length - delta;
    result.clampFades();
    return result;
}

AudioRegion trimEnd(const AudioRegion &region, int64_t newEnd)
{
    const int64_t clipFrames = region.clip ? region.clip->frameCount() : region.offset + region.length;
    const int64_t latest = region.start + (clipFrames - region.offset);
    const int64_t earliest = region.start + kMinimumLength;
    newEnd = std::clamp(newEnd, std::min(earliest, latest), latest);

    AudioRegion result = region;
    result.length = newEnd - region.start;
    result.clampFades();
    return result;
}

void placeWithOverwrite(RegionList &regions, const AudioRegion &region)
{
    RegionList result;
    result.reserve(regions.size() + 2);

    const int64_t from = region.start;
    const int64_t to = region.end();

    for (const AudioRegion &existing : regions) {
        if (existing.id == region.id)
            continue; // the region being placed replaces its old version
        if (!existing.overlaps(from, to)) {
            result.push_back(existing);
            continue;
        }

        // Part to the left of the new region survives.
        if (existing.start < from) {
            AudioRegion left = existing;
            left.length = from - existing.start;
            left.fadeOut = 0;
            left.clampFades();
            if (left.length >= kMinimumLength)
                result.push_back(left);
        }
        // Part to the right of the new region survives (with a fresh id if the
        // left part was kept too, so ids stay unique).
        if (existing.end() > to) {
            AudioRegion right = existing;
            const int64_t cut = to - existing.start;
            right.start = to;
            right.offset = existing.offset + cut;
            right.length = existing.length - cut;
            right.fadeIn = 0;
            right.clampFades();
            if (existing.start < from)
                right.id = AudioRegion::createId();
            if (right.length >= kMinimumLength)
                result.push_back(right);
        }
    }

    result.push_back(region);
    sort(result);
    regions = std::move(result);
}

AudioRegion withFadeIn(const AudioRegion &region, int64_t frames)
{
    AudioRegion result = region;
    result.fadeIn = std::clamp<int64_t>(frames, 0, region.length - std::min(region.fadeOut, region.length));
    return result;
}

AudioRegion withFadeOut(const AudioRegion &region, int64_t frames)
{
    AudioRegion result = region;
    result.fadeOut = std::clamp<int64_t>(frames, 0, region.length - std::min(region.fadeIn, region.length));
    return result;
}

bool remove(RegionList &regions, const QString &id)
{
    const int index = indexOf(regions, id);
    if (index < 0)
        return false;
    regions.erase(regions.begin() + index);
    return true;
}

} // namespace RegionOps
} // namespace gb
