#include "TimelineController.h"

#include "TransportController.h"
#include "model/Project.h"
#include "model/TrackListModel.h"

#include <algorithm>
#include <cmath>

namespace gb {

TimelineController::TimelineController(Project *project, TransportController *transport, QObject *parent)
    : QObject(parent)
    , m_project(project)
    , m_transport(transport)
{
    auto changed = [this] {
        clampScroll();
        emit viewChanged();
        emit playheadXChanged();
    };
    connect(project, &Project::timingChanged, this, changed);
    connect(project, &Project::structureChanged, this, changed);
    connect(project, &Project::cycleChanged, this, &TimelineController::viewChanged);
    connect(transport, &TransportController::positionChanged, this, [this] {
        followPlayhead();
        emit playheadXChanged();
    });
}

TimeGrid TimelineController::grid() const
{
    return m_project->grid();
}

double TimelineController::pixelsPerBeat() const
{
    return kMinPixelsPerBeat * std::pow(kMaxPixelsPerBeat / kMinPixelsPerBeat, m_zoom);
}

double TimelineController::samplesPerPixel() const
{
    return grid().samplesPerBeat() / pixelsPerBeat();
}

void TimelineController::setZoom(double zoom)
{
    zoomBy(kMinPixelsPerBeat * std::pow(kMaxPixelsPerBeat / kMinPixelsPerBeat, std::clamp(zoom, 0.0, 1.0))
               / pixelsPerBeat(),
           0.0);
}

void TimelineController::zoomBy(double factor, double anchorX)
{
    if (factor <= 0.0)
        return;
    const double anchorSample = (m_scrollX + anchorX) * samplesPerPixel();
    const double newPpb = std::clamp(pixelsPerBeat() * factor, kMinPixelsPerBeat, kMaxPixelsPerBeat);
    const double newZoom = std::log(newPpb / kMinPixelsPerBeat) / std::log(kMaxPixelsPerBeat / kMinPixelsPerBeat);
    if (std::abs(newZoom - m_zoom) < 1e-9)
        return;
    m_zoom = std::clamp(newZoom, 0.0, 1.0);
    // Keep the sample under the anchor where it was.
    m_scrollX = anchorSample / samplesPerPixel() - anchorX;
    clampScroll();
    emit viewChanged();
    emit playheadXChanged();
}

void TimelineController::setScrollX(double x)
{
    const double old = m_scrollX;
    m_scrollX = x;
    clampScroll();
    if (old != m_scrollX) {
        emit viewChanged();
        emit playheadXChanged();
    }
}

void TimelineController::setScrollY(double y)
{
    const double old = m_scrollY;
    m_scrollY = y;
    clampScroll();
    if (old != m_scrollY)
        emit viewChanged();
}

void TimelineController::setViewportWidth(double w)
{
    if (w == m_viewportWidth || w <= 0)
        return;
    m_viewportWidth = w;
    clampScroll();
    emit viewChanged();
}

void TimelineController::setViewportHeight(double h)
{
    if (h == m_viewportHeight || h <= 0)
        return;
    m_viewportHeight = h;
    clampScroll();
    emit viewChanged();
}

double TimelineController::contentWidth() const
{
    const TimeGrid g = grid();
    const auto end = std::max<int64_t>({m_project->songEnd(), m_transport->position(),
                                        m_project->cycleEnabled() ? m_project->cycleEnd() : 0});
    const double bars = std::max(64.0, std::ceil(static_cast<double>(end) / g.samplesPerBar()) + 16.0);
    return std::max(bars * g.numerator() * pixelsPerBeat(), m_viewportWidth);
}

double TimelineController::contentHeight() const
{
    return std::max((m_project->tracks()->count() + 2.0) * kTrackHeight, m_viewportHeight);
}

void TimelineController::clampScroll()
{
    m_scrollX = std::clamp(m_scrollX, 0.0, std::max(0.0, contentWidth() - m_viewportWidth));
    m_scrollY = std::clamp(m_scrollY, 0.0, std::max(0.0, contentHeight() - m_viewportHeight));
}

void TimelineController::setSnapEnabled(bool enabled)
{
    if (enabled == m_snapEnabled)
        return;
    m_snapEnabled = enabled;
    emit snapEnabledChanged();
}

double TimelineController::playheadX() const
{
    return sampleToX(m_transport->position());
}

double TimelineController::sampleToContentX(qint64 sample) const
{
    return static_cast<double>(sample) / samplesPerPixel();
}

double TimelineController::sampleToX(qint64 sample) const
{
    return sampleToContentX(sample) - m_scrollX;
}

qint64 TimelineController::xToSample(double x) const
{
    return static_cast<qint64>(std::llround((x + m_scrollX) * samplesPerPixel()));
}

int TimelineController::trackIndexAt(double y) const
{
    const double contentY = y + m_scrollY;
    if (contentY < 0)
        return -1;
    const int index = static_cast<int>(contentY / kTrackHeight);
    return index < m_project->tracks()->count() ? index : -1;
}

double TimelineController::gridBeats() const
{
    // Choose the finest musical grid whose lines are at least ~12 px apart.
    const double ppb = pixelsPerBeat();
    const double barBeats = grid().numerator();
    for (double beats : {0.25, 0.5, 1.0}) {
        if (beats * ppb >= 12.0)
            return beats;
    }
    double beats = barBeats;
    while (beats * ppb < 12.0)
        beats *= 2.0;
    return beats;
}

qint64 TimelineController::snap(qint64 sample) const
{
    return m_snapEnabled ? snapAlways(sample) : sample;
}

qint64 TimelineController::snapAlways(qint64 sample) const
{
    return grid().snap(sample, gridBeats());
}

void TimelineController::scrollBy(double dx, double dy)
{
    const double oldX = m_scrollX;
    const double oldY = m_scrollY;
    m_scrollX += dx;
    m_scrollY += dy;
    clampScroll();
    if (oldX != m_scrollX || oldY != m_scrollY) {
        emit viewChanged();
        emit playheadXChanged();
    }
}

void TimelineController::handleWheel(double dx, double dy, int modifiers, double anchorX)
{
    if (modifiers & (Qt::ControlModifier | Qt::MetaModifier)) {
        const double delta = std::abs(dy) > std::abs(dx) ? dy : dx;
        zoomBy(std::pow(1.0015, delta), anchorX);
        return;
    }
    if (modifiers & Qt::ShiftModifier)
        scrollBy(-dy, -dx);
    else
        scrollBy(-dx, -dy);
}

void TimelineController::followPlayhead()
{
    if (!m_transport->isPlaying())
        return;
    const double x = playheadX();
    if (x > m_viewportWidth - 24.0 || x < 0.0) {
        // Page so the playhead continues from the left side of the view.
        const double old = m_scrollX;
        m_scrollX = sampleToContentX(m_transport->position()) - m_viewportWidth * 0.1;
        clampScroll();
        if (old != m_scrollX)
            emit viewChanged();
    }
}

} // namespace gb
