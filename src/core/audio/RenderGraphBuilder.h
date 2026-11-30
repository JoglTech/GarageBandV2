#pragma once

#include "RenderGraph.h"

#include <QString>

namespace gb {

class Project;

/// Builds immutable render snapshots from the document model (Builder pattern).
namespace RenderGraphBuilder {

/// Snapshot for the live renderer: re-uses each track's persistent ChannelProcessor
/// so filter/compressor state survives structural edits.
RenderGraphPtr buildLive(const Project &project, const QString &inputTrackId);

/// Snapshot for offline rendering: every track gets a fresh processor so the live
/// renderer's state is never touched from the export thread.
RenderGraphPtr buildOffline(const Project &project);

} // namespace RenderGraphBuilder
} // namespace gb
