#pragma once

#include "dsp/ChannelParameters.h"
#include "model/AudioClip.h"

#include <QString>

#include <cstdint>
#include <memory>
#include <vector>

namespace gb {

namespace dsp {
class ChannelProcessor;
}

/// Immutable snapshot of everything the renderer needs to play the arrangement.
///
/// The GUI thread builds a new snapshot whenever the arrangement structure changes
/// and publishes it to the renderer (copy-on-write). Continuous parameters
/// (volume, EQ, ...) are not part of the snapshot: they live in the shared atomic
/// ChannelParameters blocks and take effect immediately.
struct RenderGraph
{
    struct Region
    {
        AudioClipPtr clip;
        int64_t start = 0;
        int64_t offset = 0;
        int64_t length = 0;
        float gain = 1.0f;
        int64_t fadeIn = 0;
        int64_t fadeOut = 0;
    };

    struct Track
    {
        QString id;
        std::shared_ptr<ChannelParameters> parameters;
        std::shared_ptr<dsp::ChannelProcessor> processor;
        std::vector<Region> regions; ///< sorted by start
        bool receivesInput = false;  ///< live input is routed to this track
    };

    std::vector<Track> tracks;
};

using RenderGraphPtr = std::shared_ptr<const RenderGraph>;

} // namespace gb
