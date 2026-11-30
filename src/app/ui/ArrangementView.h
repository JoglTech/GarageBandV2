#pragma once

#include "controllers/AppController.h"
#include "controllers/SelectionModel.h"
#include "model/AudioRegion.h"

#include <QPointer>
#include <QQuickPaintedItem>
#include <QtQml/qqmlregistration.h>

namespace gb::ui {

/// Paints the track lanes, grid, regions (waveforms, fades) of the visible viewport
/// and implements all region mouse interaction:
///  * click / Shift- or Cmd-click / rubber band: selection (also across tracks)
///  * drag body: move all selected regions (Alt: copy), also to other tracks
///  * drag lower edges: trim, drag upper corners: fade in / fade out
///
/// Only the visible part is painted, so arbitrarily long songs never create huge
/// textures. Drags are previewed locally and committed as one undo command.
class ArrangementView : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(gb::AppController *app READ app WRITE setApp NOTIFY appChanged)

public:
    explicit ArrangementView(QQuickItem *parent = nullptr);

    AppController *app() const { return m_app; }
    void setApp(AppController *app);

    void paint(QPainter *painter) override;

signals:
    void appChanged();
    /// Right click; @p onRegion tells whether a region was hit (and is now selected).
    void contextMenuRequested(double x, double y, bool onRegion);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void hoverMoveEvent(QHoverEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    enum class DragMode { None, Move, TrimStart, TrimEnd, FadeIn, FadeOut, RubberBand };

    struct Hit
    {
        int trackIndex = -1;
        Track *track = nullptr;
        const AudioRegion *region = nullptr;
        DragMode zone = DragMode::None;
    };

    struct Drag
    {
        DragMode mode = DragMode::None;
        QPointF pressPos;
        QPointF currentPos;
        bool active = false;      ///< moved beyond the click threshold
        bool copy = false;        ///< Alt held (copy instead of move)
        bool wasSelected = false; ///< the grabbed region was already selected

        // Grabbed region
        QString sourceTrackId;
        int sourceTrackIndex = -1;
        AudioRegion original;

        // Move
        QList<RegionRef> moving;
        int64_t movingMinStart = 0;
        int movingMinTrack = 0;
        int movingMaxTrack = 0;
        int64_t delta = 0;
        int trackDelta = 0;

        // Trim / fade preview of the grabbed region
        AudioRegion preview;

        // Rubber band
        QList<RegionRef> baseSelection;
    };

    Hit hitTest(const QPointF &pos) const;
    void beginMove();
    void updateDrag(const QPointF &pos);
    void updateRubberBand();
    QRectF regionRect(const AudioRegion &region, double laneY) const;

    void paintGrid(QPainter *p) const;
    void paintRegion(QPainter *p, const AudioRegion &region, double laneY, bool selected, bool ghost) const;
    void paintWaveform(QPainter *p, const AudioRegion &region, const QRectF &body, bool selected) const;
    void paintFades(QPainter *p, const AudioRegion &region, const QRectF &body, bool selected) const;
    void paintRecording(QPainter *p) const;

    QPointer<AppController> m_app;
    Drag m_drag;
    QList<QMetaObject::Connection> m_connections;
};

} // namespace gb::ui
