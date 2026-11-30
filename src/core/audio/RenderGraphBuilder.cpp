#include "RenderGraphBuilder.h"

#include "dsp/ChannelProcessor.h"
#include "model/Project.h"
#include "model/Track.h"
#include "model/TrackListModel.h"

namespace gb::RenderGraphBuilder {

namespace {
RenderGraphPtr build(const Project &project, const QString &inputTrackId, bool offline)
{
    auto graph = std::make_shared<RenderGraph>();
    const auto &tracks = project.tracks()->tracks();
    graph->tracks.reserve(static_cast<size_t>(tracks.size()));

    for (const Track *track : tracks) {
        RenderGraph::Track node;
        node.id = track->id();
        if (offline) {
            // Private copies: the export must neither disturb nor be disturbed by live meters/state.
            const ChannelParameters &live = *track->parameters();
            auto params = std::make_shared<ChannelParameters>();
            params->applyPreset(track->preset());
            params->gain = live.gain.load();
            params->pan = live.pan.load();
            params->muted = live.muted.load();
            params->solo = live.solo.load();
            params->monitoring = false;
            node.parameters = std::move(params);

            auto processor = std::make_shared<dsp::ChannelProcessor>();
            processor->prepare(project.sampleRate());
            node.processor = std::move(processor);
        } else {
            node.parameters = track->parameters();
            node.processor = track->processor();
        }
        node.receivesInput = !offline && !inputTrackId.isEmpty() && track->id() == inputTrackId;

        node.regions.reserve(track->regions().size());
        for (const AudioRegion &region : track->regions()) {
            if (!region.isValid())
                continue;
            node.regions.push_back({region.clip, region.start, region.offset, region.length, region.gain, region.fadeIn,
                                    region.fadeOut});
        }
        graph->tracks.push_back(std::move(node));
    }
    return graph;
}
} // namespace

RenderGraphPtr buildLive(const Project &project, const QString &inputTrackId)
{
    return build(project, inputTrackId, false);
}

RenderGraphPtr buildOffline(const Project &project)
{
    return build(project, QString(), true);
}

} // namespace gb::RenderGraphBuilder
