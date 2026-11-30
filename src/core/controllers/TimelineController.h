#pragma once

#include "model/TimeGrid.h"

#include <QObject>

#include <cstdint>

namespace gb {

class Project;
class TransportController;

/// View state of the arrangement area: zoom, scrolling, snapping and all
/// sample <-> pixel conversions. QML and the painted items only ever ask this
/// object where things are.
class TimelineController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(double zoom READ zoom WRITE setZoom NOTIFY viewChanged)
    Q_PROPERTY(double pixelsPerBeat READ pixelsPerBeat NOTIFY viewChanged)
    Q_PROPERTY(double scrollX READ scrollX WRITE setScrollX NOTIFY viewChanged)
    Q_PROPERTY(double scrollY READ scrollY WRITE setScrollY NOTIFY viewChanged)
    Q_PROPERTY(double viewportWidth READ viewportWidth WRITE setViewportWidth NOTIFY viewChanged)
    Q_PROPERTY(double viewportHeight READ viewportHeight WRITE setViewportHeight NOTIFY viewChanged)
    Q_PROPERTY(double contentWidth READ contentWidth NOTIFY viewChanged)
    Q_PROPERTY(double contentHeight READ contentHeight NOTIFY viewChanged)
    Q_PROPERTY(int trackHeight READ trackHeight CONSTANT)
    Q_PROPERTY(bool snapEnabled READ snapEnabled WRITE setSnapEnabled NOTIFY snapEnabledChanged)
    Q_PROPERTY(double playheadX READ playheadX NOTIFY playheadXChanged)

public:
    static constexpr double kMinPixelsPerBeat = 3.0;
    static constexpr double kMaxPixelsPerBeat = 480.0;
    static constexpr int kTrackHeight = 92;

    TimelineController(Project *project, TransportController *transport, QObject *parent = nullptr);

    double zoom() const { return m_zoom; }
    void setZoom(double zoom);
    double pixelsPerBeat() const;
    double scrollX() const { return m_scrollX; }
    void setScrollX(double x);
    double scrollY() const { return m_scrollY; }
    void setScrollY(double y);
    double viewportWidth() const { return m_viewportWidth; }
    void setViewportWidth(double w);
    double viewportHeight() const { return m_viewportHeight; }
    void setViewportHeight(double h);
    double contentWidth() const;
    double contentHeight() const;
    int trackHeight() const { return kTrackHeight; }
    bool snapEnabled() const { return m_snapEnabled; }
    void setSnapEnabled(bool enabled);
    double playheadX() const;

    // Conversions (x is relative to the viewport's left edge)
    TimeGrid grid() const;
    double samplesPerPixel() const;
    Q_INVOKABLE double sampleToX(qint64 sample) const;
    Q_INVOKABLE qint64 xToSample(double x) const;
    double sampleToContentX(qint64 sample) const;
    Q_INVOKABLE int trackIndexAt(double y) const;
    Q_INVOKABLE double trackY(int index) const { return index * kTrackHeight - m_scrollY; }

    /// Grid resolution (in beats) that suits the current zoom level.
    double gridBeats() const;
    /// Snaps to the grid if snapping is enabled.
    Q_INVOKABLE qint64 snap(qint64 sample) const;
    qint64 snapAlways(qint64 sample) const;

    Q_INVOKABLE void scrollBy(double dx, double dy);
    Q_INVOKABLE void zoomBy(double factor, double anchorX);
    /// Wheel handling shared by all timeline items: plain = scroll, shift = horizontal,
    /// ctrl/cmd = zoom around @p anchorX.
    Q_INVOKABLE void handleWheel(double dx, double dy, int modifiers, double anchorX);
    Q_INVOKABLE void zoomIn() { zoomBy(1.25, m_viewportWidth / 2); }
    Q_INVOKABLE void zoomOut() { zoomBy(0.8, m_viewportWidth / 2); }

signals:
    void viewChanged();
    void snapEnabledChanged();
    void playheadXChanged();

private:
    void clampScroll();
    void followPlayhead();

    Project *m_project;
    TransportController *m_transport;
    double m_zoom = 0.45;
    double m_scrollX = 0.0;
    double m_scrollY = 0.0;
    double m_viewportWidth = 800.0;
    double m_viewportHeight = 400.0;
    bool m_snapEnabled = true;
};

} // namespace gb
