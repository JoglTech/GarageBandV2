#include "TimelineRuler.h"

#include "Theme.h"
#include "controllers/TimelineController.h"
#include "controllers/TransportController.h"
#include "model/Project.h"

#include <QPainter>

#include <algorithm>
#include <cmath>

namespace gb::ui {

TimelineRuler::TimelineRuler(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAcceptedMouseButtons(Qt::LeftButton);
    setOpaquePainting(true);
}

void TimelineRuler::setApp(AppController *app)
{
    if (app == m_app)
        return;
    for (const auto &c : std::as_const(m_connections))
        disconnect(c);
    m_connections.clear();
    m_app = app;
    if (app) {
        auto repaint = [this] { update(); };
        m_connections << connect(app->timeline(), &TimelineController::viewChanged, this, repaint)
                      << connect(app->project(), &Project::cycleChanged, this, repaint)
                      << connect(app->project(), &Project::timingChanged, this, repaint);
    }
    emit appChanged();
    update();
}

void TimelineRuler::paint(QPainter *p)
{
    const Theme &t = Theme::palette();
    p->fillRect(QRectF(0, 0, width(), height()), t.ruler);
    if (!m_app)
        return;

    TimelineController *tl = m_app->timeline();
    const Project *project = m_app->project();
    const TimeGrid grid = tl->grid();
    const double barPixels = grid.samplesPerBar() / tl->samplesPerPixel();
    const double beatPixels = barPixels / grid.numerator();

    // Cycle area
    if (project->cycleEnabled()) {
        const double x0 = tl->sampleToX(project->cycleStart());
        const double x1 = tl->sampleToX(project->cycleEnd());
        const QRectF r(x0, 1, x1 - x0, kCycleStripHeight);
        p->fillRect(r, t.cycle);
        p->fillRect(QRectF(x0, 1, x1 - x0, 1), t.cycle.lighter(130));
    }

    // Label every n-th bar so numbers never overlap.
    int labelStep = 1;
    while (barPixels * labelStep < 34.0)
        labelStep *= 2;

    QFont font = p->font();
    font.setPixelSize(11);
    p->setFont(font);

    const auto firstBar = static_cast<int64_t>(std::floor(static_cast<double>(tl->xToSample(0)) / grid.samplesPerBar()));
    for (int64_t bar = std::max<int64_t>(0, firstBar);; ++bar) {
        const double x = std::round(tl->sampleToX(static_cast<qint64>(std::llround(bar * grid.samplesPerBar()))));
        if (x > width())
            break;
        const bool labelled = bar % labelStep == 0;
        if (labelled) {
            p->fillRect(QRectF(x, 0, 1, height()), QColor(0x80, 0x80, 0x80));
            p->setPen(project->cycleEnabled() && x >= tl->sampleToX(project->cycleStart())
                              && x < tl->sampleToX(project->cycleEnd())
                          ? t.textDark
                          : t.text);
            p->drawText(QRectF(x + 4, 0, 60, kCycleStripHeight + 2), Qt::AlignLeft | Qt::AlignVCenter,
                        QString::number(bar + 1));
        } else if (barPixels >= 6.0) {
            p->fillRect(QRectF(x, height() - 9, 1, 9), QColor(0x70, 0x70, 0x70));
        }
        if (beatPixels >= 7.0) {
            for (int b = 1; b < grid.numerator(); ++b) {
                const double bx = std::round(x + b * beatPixels);
                if (bx > width())
                    break;
                p->fillRect(QRectF(bx, height() - 5, 1, 5), QColor(0x62, 0x62, 0x62));
            }
        }
    }

    p->fillRect(QRectF(0, height() - 1, width(), 1), t.panelBorder);
}

void TimelineRuler::mousePressEvent(QMouseEvent *event)
{
    if (!m_app) {
        event->ignore();
        return;
    }
    TimelineController *tl = m_app->timeline();
    Project *project = m_app->project();
    const QPointF pos = event->position();
    const qint64 sample = std::max<qint64>(0, tl->xToSample(pos.x()));

    if (pos.y() <= kCycleStripHeight + 2) {
        const double x0 = tl->sampleToX(project->cycleStart());
        const double x1 = tl->sampleToX(project->cycleEnd());
        if (project->cycleEnabled() && pos.x() >= x0 && pos.x() < x1) {
            m_mode = Mode::MoveCycle;
            m_anchorSample = sample;
            m_cycleStartAtPress = project->cycleStart();
            m_cycleLengthAtPress = project->cycleEnd() - project->cycleStart();
        } else {
            m_mode = Mode::CreateCycle;
            m_anchorSample = tl->snapAlways(sample);
        }
    } else {
        m_mode = Mode::Seek;
        m_app->transport()->seek(tl->snap(sample));
    }
    event->accept();
}

void TimelineRuler::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_app || m_mode == Mode::None) {
        event->ignore();
        return;
    }
    TimelineController *tl = m_app->timeline();
    Project *project = m_app->project();
    const qint64 sample = std::max<qint64>(0, tl->xToSample(event->position().x()));

    switch (m_mode) {
    case Mode::Seek:
        m_app->transport()->seek(tl->snap(sample));
        break;
    case Mode::CreateCycle: {
        const qint64 current = tl->snapAlways(sample);
        const qint64 start = std::min(m_anchorSample, current);
        const qint64 end = std::max(m_anchorSample, current);
        if (end > start) {
            project->setCycleRange(start, end);
            project->setCycleEnabled(true);
        }
        break;
    }
    case Mode::MoveCycle: {
        const qint64 start = std::max<qint64>(0, tl->snapAlways(m_cycleStartAtPress + (sample - m_anchorSample)));
        project->setCycleRange(start, start + m_cycleLengthAtPress);
        break;
    }
    case Mode::None:
        break;
    }
    event->accept();
}

void TimelineRuler::mouseReleaseEvent(QMouseEvent *event)
{
    // A simple click in the cycle strip toggles the cycle (like the cycle button).
    if (m_app && m_mode == Mode::CreateCycle) {
        TimelineController *tl = m_app->timeline();
        const qint64 current = tl->snapAlways(std::max<qint64>(0, tl->xToSample(event->position().x())));
        if (current == m_anchorSample)
            m_app->transport()->toggleCycle();
    }
    m_mode = Mode::None;
    event->accept();
}

void TimelineRuler::wheelEvent(QWheelEvent *event)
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
