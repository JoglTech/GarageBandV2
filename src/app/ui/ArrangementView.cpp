#include "ArrangementView.h"

#include "Theme.h"
#include "controllers/EditController.h"
#include "controllers/SelectionModel.h"
#include "controllers/TimelineController.h"
#include "controllers/TransportController.h"
#include "model/Project.h"
#include "model/Track.h"
#include "model/TrackListModel.h"

#include <QCursor>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>
#include <limits>

namespace gb::ui {

namespace {
constexpr double kHeaderHeight = 15.0;
constexpr double kDragThreshold = 4.0;
constexpr double kEdgeWidth = 6.0;
constexpr double kFadeHandleWidth = 12.0;

bool isToggleModifier(Qt::KeyboardModifiers m)
{
    // Shift-click or Cmd-click (Ctrl on Windows) adds/removes regions.
    return m.testFlag(Qt::ShiftModifier) || m.testFlag(Qt::ControlModifier);
}
} // namespace

ArrangementView::ArrangementView(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAcceptedMouseButtons(Qt::LeftButton | Qt::RightButton);
    setAcceptHoverEvents(true);
    setOpaquePainting(true);
    setAntialiasing(true);
}

void ArrangementView::setApp(AppController *app)
{
    if (app == m_app)
        return;
    for (const auto &c : std::as_const(m_connections))
        disconnect(c);
    m_connections.clear();
    m_app = app;
    m_drag = {};

    if (app) {
        auto repaint = [this] { update(); };
        m_connections << connect(app->timeline(), &TimelineController::viewChanged, this, repaint)
                      << connect(app->project(), &Project::structureChanged, this, repaint)
                      << connect(app->selection(), &SelectionModel::trackChanged, this, repaint)
                      << connect(app->selection(), &SelectionModel::trackIndexChanged, this, repaint)
                      << connect(app->selection(), &SelectionModel::regionChanged, this, repaint)
                      << connect(app->transport(), &TransportController::recordingChanged, this, repaint)
                      << connect(app->transport(), &TransportController::positionChanged, this, [this] {
                             if (m_app && m_app->transport()->isRecording())
                                 update();
                         });
    }
    emit appChanged();
    update();
}

QRectF ArrangementView::regionRect(const AudioRegion &region, double laneY) const
{
    TimelineController *tl = m_app->timeline();
    const double x0 = tl->sampleToX(region.start);
    const double x1 = tl->sampleToX(region.end());
    return QRectF(x0 + 0.5, laneY + 1.5, std::max(2.0, x1 - x0 - 1.0), tl->trackHeight() - 4.0);
}

// ---------------------------------------------------------------- painting

void ArrangementView::paint(QPainter *p)
{
    const Theme &t = Theme::palette();
    p->fillRect(QRectF(0, 0, width(), height()), t.laneEmpty);
    if (!m_app)
        return;

    TimelineController *tl = m_app->timeline();
    SelectionModel *selection = m_app->selection();
    const auto &tracks = m_app->project()->tracks()->tracks();
    const int th = tl->trackHeight();
    const Track *selectedTrack = selection->track();
    const bool moving = m_drag.active && m_drag.mode == DragMode::Move;
    const bool editingOne = m_drag.active
                            && (m_drag.mode == DragMode::TrimStart || m_drag.mode == DragMode::TrimEnd
                                || m_drag.mode == DragMode::FadeIn || m_drag.mode == DragMode::FadeOut);

    // Lanes
    for (int i = 0; i < tracks.size(); ++i) {
        const double y = tl->trackY(i);
        if (y > height() || y + th < 0)
            continue;
        p->fillRect(QRectF(0, y, width(), th), tracks[i] == selectedTrack ? t.laneSelected : t.lane);
    }

    paintGrid(p);

    // Regions in place
    for (int i = 0; i < tracks.size(); ++i) {
        const double y = tl->trackY(i);
        if (y > height() || y + th < 0)
            continue;
        p->fillRect(QRectF(0, y + th - 1, width(), 1), t.laneSeparator);

        for (const AudioRegion &region : tracks[i]->regions()) {
            const bool selected = selection->isSelected(tracks[i]->id(), region.id);
            if (moving && m_drag.moving.contains(RegionRef{tracks[i]->id(), region.id})) {
                // While moving, the original stays as a ghost (or fully visible when copying).
                paintRegion(p, region, y, false, !m_drag.copy);
                continue;
            }
            if (editingOne && region.id == m_drag.original.id && tracks[i]->id() == m_drag.sourceTrackId) {
                paintRegion(p, m_drag.preview, y, true, false);
                continue;
            }
            paintRegion(p, region, y, selected, false);
        }
    }

    // Move preview
    if (moving) {
        const Project *project = m_app->project();
        for (const RegionRef &ref : std::as_const(m_drag.moving)) {
            const Track *track = project->trackById(ref.trackId);
            const AudioRegion *region = track ? track->regionById(ref.regionId) : nullptr;
            if (!region)
                continue;
            AudioRegion moved = *region;
            moved.start += m_drag.delta;
            paintRegion(p, moved, tl->trackY(project->indexOfTrack(track) + m_drag.trackDelta), true, false);
        }
    }

    paintRecording(p);

    // Rubber band
    if (m_drag.active && m_drag.mode == DragMode::RubberBand) {
        const QRectF band = QRectF(m_drag.pressPos, m_drag.currentPos).normalized();
        QColor fill = t.accent;
        fill.setAlpha(45);
        p->fillRect(band, fill);
        p->setPen(QPen(t.accentLight, 1.0));
        p->setBrush(Qt::NoBrush);
        p->drawRect(band);
    }
}

void ArrangementView::paintGrid(QPainter *p) const
{
    const Theme &t = Theme::palette();
    TimelineController *tl = m_app->timeline();
    const TimeGrid grid = tl->grid();
    const double stepBeats = tl->gridBeats();
    const double stepSamples = stepBeats * grid.samplesPerBeat();
    if (stepSamples <= 0)
        return;

    const auto first = static_cast<int64_t>(std::floor(static_cast<double>(tl->xToSample(0)) / stepSamples));
    for (int64_t k = std::max<int64_t>(0, first);; ++k) {
        const double x = std::round(tl->sampleToX(static_cast<qint64>(std::llround(k * stepSamples))));
        if (x > width())
            break;
        const double beats = static_cast<double>(k) * stepBeats;
        const double inBar = std::fmod(beats, grid.numerator());
        const bool isBar = inBar < 1e-6 || grid.numerator() - inBar < 1e-6;
        p->fillRect(QRectF(x, 0, 1, height()), isBar ? t.gridBar : t.gridBeat);
    }
}

void ArrangementView::paintRegion(QPainter *p, const AudioRegion &region, double laneY, bool selected,
                                  bool ghost) const
{
    const Theme &t = Theme::palette();
    const QRectF rect = regionRect(region, laneY);
    if (rect.right() < -2 || rect.left() > width() + 2)
        return;

    p->save();
    p->setOpacity(ghost ? 0.35 : 1.0);
    p->setRenderHint(QPainter::Antialiasing, true);

    QPainterPath shape;
    shape.addRoundedRect(rect, 3, 3);
    p->fillPath(shape, selected ? t.regionBodySelected : t.regionBody);

    p->setClipPath(shape);
    const QRectF header(rect.left(), rect.top(), rect.width(), kHeaderHeight);
    p->fillRect(header, selected ? t.regionHeaderSelected : t.regionHeader);

    // Name (plus gain if not unity), kept visible when the region starts left of the viewport.
    QFont font = p->font();
    font.setPixelSize(11);
    p->setFont(font);
    p->setPen(selected ? t.textDark : QColor(Qt::white));
    const double textLeft = std::max(rect.left(), 0.0) + 5.0;
    const double textWidth = rect.right() - textLeft - 4.0;
    if (textWidth > 12.0) {
        QString label = region.name;
        if (std::abs(region.gain - 1.0f) > 1e-4f) {
            const double db = region.gain > 1e-6f ? 20.0 * std::log10(region.gain) : -120.0;
            label += QStringLiteral("  (%1%2 dB)").arg(db > 0 ? QStringLiteral("+") : QString()).arg(db, 0, 'f', 1);
        }
        const QString elided = p->fontMetrics().elidedText(label, Qt::ElideRight, static_cast<int>(textWidth));
        p->drawText(QRectF(textLeft, header.top(), textWidth, header.height()), Qt::AlignVCenter | Qt::AlignLeft,
                    elided);
    }

    const QRectF body(rect.left(), header.bottom() + 1.0, rect.width(), rect.height() - kHeaderHeight - 3.0);
    p->setRenderHint(QPainter::Antialiasing, false);
    paintWaveform(p, region, body, selected);
    p->setRenderHint(QPainter::Antialiasing, true);
    paintFades(p, region, body, selected);
    p->setClipping(false);

    p->setPen(QPen(selected ? QColor(255, 255, 255, 220) : t.regionBorder, selected ? 1.3 : 1.0));
    p->setBrush(Qt::NoBrush);
    p->drawPath(shape);

    // Fade handles in the upper corners of selected regions.
    if (selected && !ghost && rect.width() > 3 * kFadeHandleWidth) {
        p->setPen(Qt::NoPen);
        p->setBrush(QColor(28, 43, 64, 200));
        const double size = 6.0;
        QPolygonF leftHandle{QPointF(rect.left() + 1, rect.top() + 1), QPointF(rect.left() + 1 + size, rect.top() + 1),
                             QPointF(rect.left() + 1, rect.top() + 1 + size)};
        QPolygonF rightHandle{QPointF(rect.right() - 1, rect.top() + 1),
                              QPointF(rect.right() - 1 - size, rect.top() + 1),
                              QPointF(rect.right() - 1, rect.top() + 1 + size)};
        p->drawPolygon(leftHandle);
        p->drawPolygon(rightHandle);
    }
    p->restore();
}

void ArrangementView::paintWaveform(QPainter *p, const AudioRegion &region, const QRectF &body, bool selected) const
{
    if (!region.clip || body.height() < 4)
        return;
    const Theme &t = Theme::palette();
    TimelineController *tl = m_app->timeline();

    const double left = std::max(body.left(), 0.0);
    const double right = std::min(body.right(), width());
    if (right <= left)
        return;

    const double centerY = body.center().y();
    const double half = body.height() / 2.0 - 1.0;
    const int64_t firstFrame = region.offset;
    const int64_t lastFrame = region.offset + region.length;
    const bool hasFades = region.fadeIn > 0 || region.fadeOut > 0;

    QVector<QLineF> lines;
    lines.reserve(static_cast<int>(right - left) + 2);
    for (int px = static_cast<int>(std::floor(left)); px < static_cast<int>(std::ceil(right)); ++px) {
        int64_t f0 = region.offset + (tl->xToSample(px) - region.start);
        int64_t f1 = region.offset + (tl->xToSample(px + 1) - region.start);
        f0 = std::clamp(f0, firstFrame, lastFrame);
        f1 = std::clamp(f1, firstFrame, lastFrame);
        if (f0 >= lastFrame)
            break;
        if (f1 <= f0)
            f1 = f0 + 1;
        const AudioClip::Peak peak = region.clip->peakInRange(f0, f1);
        float gain = region.gain;
        if (hasFades)
            gain *= fadeEnvelope((f0 + f1) / 2 - region.offset, region.length, region.fadeIn, region.fadeOut);
        const double hi = std::clamp(static_cast<double>(peak.max * gain), -1.0, 1.0);
        const double lo = std::clamp(static_cast<double>(peak.min * gain), -1.0, 1.0);
        const double y1 = centerY - hi * half;
        double y2 = centerY - lo * half;
        if (y2 - y1 < 1.0)
            y2 = y1 + 1.0;
        lines.append(QLineF(px + 0.5, y1, px + 0.5, y2));
    }
    p->setPen(QPen(selected ? t.regionWaveSelected : t.regionWave, 1.0));
    p->drawLines(lines);
}

void ArrangementView::paintFades(QPainter *p, const AudioRegion &region, const QRectF &body, bool selected) const
{
    if (region.fadeIn <= 0 && region.fadeOut <= 0)
        return;
    TimelineController *tl = m_app->timeline();
    const double spp = tl->samplesPerPixel();
    const QColor shade(0, 0, 0, 70);
    const QColor line = selected ? QColor(255, 255, 255, 230) : QColor(230, 240, 255, 190);

    auto drawFade = [&](bool fadeIn) {
        const double widthPx = static_cast<double>(fadeIn ? region.fadeIn : region.fadeOut) / spp;
        if (widthPx < 1.0)
            return;
        const double x0 = fadeIn ? body.left() : body.right() - widthPx;
        QPainterPath curve;
        QPainterPath area;
        const int steps = std::clamp(static_cast<int>(widthPx / 3.0), 4, 64);
        for (int i = 0; i <= steps; ++i) {
            const double u = static_cast<double>(i) / steps;
            const double level = fadeIn ? fadeCurve(u) : fadeCurve(1.0 - u);
            const QPointF pt(x0 + u * widthPx, body.bottom() - level * body.height());
            if (i == 0) {
                curve.moveTo(pt);
                area.moveTo(x0, body.top());
                area.lineTo(pt);
            } else {
                curve.lineTo(pt);
                area.lineTo(pt);
            }
        }
        area.lineTo(x0 + widthPx, body.top());
        area.closeSubpath();
        p->fillPath(area, shade);
        p->setPen(QPen(line, 1.2));
        p->setBrush(Qt::NoBrush);
        p->drawPath(curve);
    };
    drawFade(true);
    drawFade(false);
}

void ArrangementView::paintRecording(QPainter *p) const
{
    TransportController *transport = m_app->transport();
    if (!transport->isRecording())
        return;
    const Project *project = m_app->project();
    const Track *track = project->trackById(transport->recordTrackId());
    if (!track)
        return;

    const Theme &t = Theme::palette();
    TimelineController *tl = m_app->timeline();
    const qint64 start = transport->recordStart();
    const qint64 end = std::max(start, transport->position());
    const double x0 = tl->sampleToX(start);
    const double x1 = std::max(x0 + 2.0, tl->sampleToX(end));
    const double y = tl->trackY(project->indexOfTrack(track));
    const QRectF rect(x0 + 0.5, y + 1.5, x1 - x0, tl->trackHeight() - 4.0);

    p->save();
    p->setRenderHint(QPainter::Antialiasing, true);
    QPainterPath shape;
    shape.addRoundedRect(rect, 3, 3);
    p->fillPath(shape, t.recordBody);
    p->setClipPath(shape);
    p->fillRect(QRectF(rect.left(), rect.top(), rect.width(), kHeaderHeight), t.recordHeader);
    QFont font = p->font();
    font.setPixelSize(11);
    p->setFont(font);
    p->setPen(Qt::white);
    p->drawText(QRectF(std::max(rect.left(), 0.0) + 5, rect.top(), 200, kHeaderHeight), Qt::AlignVCenter,
                tr("Recording…"));
    p->restore();
}

// ---------------------------------------------------------------- interaction

ArrangementView::Hit ArrangementView::hitTest(const QPointF &pos) const
{
    Hit hit;
    if (!m_app)
        return hit;
    TimelineController *tl = m_app->timeline();
    hit.trackIndex = tl->trackIndexAt(pos.y());
    if (hit.trackIndex < 0)
        return hit;
    hit.track = m_app->project()->tracks()->at(hit.trackIndex);
    const double laneY = tl->trackY(hit.trackIndex);

    const RegionList &regions = hit.track->regions();
    for (auto it = regions.rbegin(); it != regions.rend(); ++it) {
        const QRectF r = regionRect(*it, laneY);
        if (pos.x() < r.left() || pos.x() >= r.right())
            continue;
        hit.region = &*it;
        const bool inHeader = pos.y() <= r.top() + kHeaderHeight;
        const double fadeZone = std::min(kFadeHandleWidth, r.width() / 4.0);
        const double edge = std::min(kEdgeWidth, r.width() / 4.0);
        if (inHeader && pos.x() - r.left() < fadeZone)
            hit.zone = DragMode::FadeIn;
        else if (inHeader && r.right() - pos.x() < fadeZone)
            hit.zone = DragMode::FadeOut;
        else if (pos.x() - r.left() < edge)
            hit.zone = DragMode::TrimStart;
        else if (r.right() - pos.x() < edge)
            hit.zone = DragMode::TrimEnd;
        else
            hit.zone = DragMode::Move;
        break;
    }
    return hit;
}

void ArrangementView::mousePressEvent(QMouseEvent *event)
{
    if (!m_app) {
        event->ignore();
        return;
    }
    SelectionModel *selection = m_app->selection();
    const QPointF pos = event->position();
    const Hit hit = hitTest(pos);
    m_drag = {};
    m_drag.pressPos = pos;
    m_drag.currentPos = pos;

    if (event->button() == Qt::RightButton) {
        if (hit.region) {
            if (!selection->isSelected(hit.track->id(), hit.region->id))
                selection->selectRegion(hit.track, hit.region->id);
        } else if (hit.track) {
            selection->selectTrack(hit.track);
        }
        emit contextMenuRequested(pos.x(), pos.y(), hit.region != nullptr);
        event->accept();
        return;
    }

    const Qt::KeyboardModifiers mods = event->modifiers();

    if (!hit.region) {
        // Empty space: start a rubber band (Shift/Cmd keeps the current selection).
        if (isToggleModifier(mods)) {
            m_drag.baseSelection = selection->regions();
        } else {
            if (hit.track)
                selection->selectTrack(hit.track);
            selection->clearRegion();
        }
        m_drag.mode = DragMode::RubberBand;
        event->accept();
        return;
    }

    const AudioRegion region = *hit.region; // copy before any selection signal runs
    if (isToggleModifier(mods)) {
        selection->toggleRegion(hit.track, region.id);
        event->accept();
        return;
    }

    m_drag.wasSelected = selection->isSelected(hit.track->id(), region.id);
    if (!m_drag.wasSelected)
        selection->selectRegion(hit.track, region.id);

    m_drag.mode = hit.zone;
    m_drag.sourceTrackId = hit.track->id();
    m_drag.sourceTrackIndex = hit.trackIndex;
    m_drag.original = region;
    m_drag.preview = region;
    event->accept();
}

void ArrangementView::beginMove()
{
    const Project *project = m_app->project();
    m_drag.moving = m_app->selection()->regions();
    if (!m_drag.moving.contains(RegionRef{m_drag.sourceTrackId, m_drag.original.id}))
        m_drag.moving.append(RegionRef{m_drag.sourceTrackId, m_drag.original.id});

    m_drag.movingMinStart = std::numeric_limits<int64_t>::max();
    m_drag.movingMinTrack = std::numeric_limits<int>::max();
    m_drag.movingMaxTrack = -1;
    for (const RegionRef &ref : std::as_const(m_drag.moving)) {
        const Track *track = project->trackById(ref.trackId);
        const AudioRegion *region = track ? track->regionById(ref.regionId) : nullptr;
        if (!region)
            continue;
        const int index = project->indexOfTrack(track);
        m_drag.movingMinStart = std::min(m_drag.movingMinStart, region->start);
        m_drag.movingMinTrack = std::min(m_drag.movingMinTrack, index);
        m_drag.movingMaxTrack = std::max(m_drag.movingMaxTrack, index);
    }
}

void ArrangementView::updateDrag(const QPointF &pos)
{
    TimelineController *tl = m_app->timeline();
    const Project *project = m_app->project();
    m_drag.currentPos = pos;
    const auto dx = static_cast<int64_t>(std::llround((pos.x() - m_drag.pressPos.x()) * tl->samplesPerPixel()));

    switch (m_drag.mode) {
    case DragMode::Move: {
        const int64_t newStart = tl->snap(m_drag.original.start + dx);
        m_drag.delta = std::max(newStart - m_drag.original.start, -m_drag.movingMinStart);
        const int count = project->tracks()->count();
        const auto row = static_cast<int>(std::floor((pos.y() + tl->scrollY()) / tl->trackHeight()));
        const int rawDelta = std::clamp(row, 0, std::max(0, count - 1)) - m_drag.sourceTrackIndex;
        m_drag.trackDelta = std::clamp(rawDelta, -m_drag.movingMinTrack, count - 1 - m_drag.movingMaxTrack);
        break;
    }
    case DragMode::TrimStart:
        m_drag.preview = RegionOps::trimStart(m_drag.original, tl->snap(m_drag.original.start + dx));
        break;
    case DragMode::TrimEnd:
        m_drag.preview = RegionOps::trimEnd(m_drag.original, tl->snap(m_drag.original.end() + dx));
        break;
    case DragMode::FadeIn:
        m_drag.preview = RegionOps::withFadeIn(m_drag.original, m_drag.original.fadeIn + dx);
        break;
    case DragMode::FadeOut:
        m_drag.preview = RegionOps::withFadeOut(m_drag.original, m_drag.original.fadeOut - dx);
        break;
    case DragMode::RubberBand:
        updateRubberBand();
        break;
    case DragMode::None:
        break;
    }
}

void ArrangementView::updateRubberBand()
{
    TimelineController *tl = m_app->timeline();
    const Project *project = m_app->project();
    const QRectF band = QRectF(m_drag.pressPos, m_drag.currentPos).normalized();

    QList<RegionRef> hits = m_drag.baseSelection;
    const auto &tracks = project->tracks()->tracks();
    for (int i = 0; i < tracks.size(); ++i) {
        const double laneY = tl->trackY(i);
        for (const AudioRegion &region : tracks[i]->regions()) {
            if (regionRect(region, laneY).intersects(band)) {
                const RegionRef ref{tracks[i]->id(), region.id};
                if (!hits.contains(ref))
                    hits.append(ref);
            }
        }
    }
    if (hits.isEmpty())
        m_app->selection()->clearRegion();
    else
        m_app->selection()->setRegions(hits);
}

void ArrangementView::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_app || m_drag.mode == DragMode::None) {
        event->ignore();
        return;
    }
    const QPointF pos = event->position();
    if (!m_drag.active) {
        if ((pos - m_drag.pressPos).manhattanLength() < kDragThreshold)
            return;
        m_drag.active = true;
        if (m_drag.mode == DragMode::Move)
            beginMove();
    }
    m_drag.copy = event->modifiers().testFlag(Qt::AltModifier);
    updateDrag(pos);
    update();
}

void ArrangementView::mouseReleaseEvent(QMouseEvent *event)
{
    if (!m_app) {
        event->ignore();
        return;
    }
    const Drag drag = m_drag;
    m_drag = {};
    EditController *edit = m_app->edit();

    if (drag.active) {
        switch (drag.mode) {
        case DragMode::Move:
            edit->moveRegions(drag.moving, drag.delta, drag.trackDelta, event->modifiers().testFlag(Qt::AltModifier));
            break;
        case DragMode::TrimStart:
        case DragMode::TrimEnd:
            edit->updateRegion(drag.sourceTrackId, drag.preview, tr("Trim Region"));
            break;
        case DragMode::FadeIn:
            edit->updateRegion(drag.sourceTrackId, drag.preview, tr("Fade In"));
            break;
        case DragMode::FadeOut:
            edit->updateRegion(drag.sourceTrackId, drag.preview, tr("Fade Out"));
            break;
        case DragMode::RubberBand:
        case DragMode::None:
            break;
        }
    } else if (drag.wasSelected && drag.mode != DragMode::None && drag.mode != DragMode::RubberBand) {
        // A plain click on an already selected region selects only that region.
        if (Track *track = m_app->project()->trackById(drag.sourceTrackId))
            m_app->selection()->selectRegion(track, drag.original.id);
    }
    update();
    event->accept();
}

void ArrangementView::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (!m_app || event->button() != Qt::LeftButton) {
        event->ignore();
        return;
    }
    // Double-clicking the empty area below the tracks adds a track (like GarageBand).
    if (!hitTest(event->position()).track)
        m_app->edit()->addTrack();
    event->accept();
}

void ArrangementView::hoverMoveEvent(QHoverEvent *event)
{
    switch (hitTest(event->position()).zone) {
    case DragMode::TrimStart:
    case DragMode::TrimEnd:
        setCursor(Qt::SizeHorCursor);
        break;
    case DragMode::FadeIn:
    case DragMode::FadeOut:
        setCursor(Qt::CrossCursor);
        break;
    default:
        setCursor(Qt::ArrowCursor);
        break;
    }
}

void ArrangementView::wheelEvent(QWheelEvent *event)
{
    if (!m_app) {
        event->ignore();
        return;
    }
    QPointF delta = event->pixelDelta();
    if (delta.isNull())
        delta = QPointF(event->angleDelta()) / 3.0;
    m_app->timeline()->handleWheel(delta.x(), delta.y(), static_cast<int>(event->modifiers()), event->position().x());
    event->accept();
}

} // namespace gb::ui
