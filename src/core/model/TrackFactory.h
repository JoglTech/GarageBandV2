#pragma once

#include <memory>

namespace gb {

class Project;
class Track;

/// Creates tracks with sensible defaults (Factory pattern).
namespace TrackFactory {

/// New audio track named "Audio N" (N = first free number) with the default patch.
std::unique_ptr<Track> createAudioTrack(const Project &project);

} // namespace TrackFactory
} // namespace gb
