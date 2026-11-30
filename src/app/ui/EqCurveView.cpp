#include "EqCurveView.h"

#include "dsp/ChannelProcessor.h"

#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>

namespace gb::ui {

namespace {
constexpr double kMinHz = 20.0;
constexpr double kMaxHz = 20000.0;
constexpr double kRangeDb = 18.0;
} // namespace

EqCurveView::EqCurveView(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
}

void EqCurveView::setTrack(Track *track)
{
    if (track == m_track)
        return;
    disconnect(m_connection);
    m_track = track;
    if (track)
        m_connection = connect(track, &Track::insertsChanged, this, [this] { update(); });
    emit trackChanged();
    update();
}

void EqCurveView::setSampleRate(double rate)
{
    if (rate == m_sampleRate || rate <= 0)
        return;
    m_sampleRate = rate;
    emit sampleRateChanged();
    update();
}

void EqCurveView::paint(QPainter *p)
{
    const QRectF r(0, 0, width(), height());
    p->setRenderHint(QPainter::Antialiasing, true);
    p->fillRect(r, QColor(0x12, 0x1d, 0x33));

    auto xFor = [&](double hz) { return std::log(hz / kMinHz) / std::log(kMaxHz / kMinHz) * r.width(); };
    auto yFor = [&](double db) { return r.height() / 2.0 - db / kRangeDb * (r.height() / 2.0 - 6.0); };

    // Grid
    QFont font = p->font();
    font.setPixelSize(10);
    p->setFont(font);
    for (double hz : {50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0}) {
        const double x = xFor(hz);
        p->setPen(QColor(255, 255, 255, 28));
        p->drawLine(QPointF(x, 0), QPointF(x, r.height()));
        p->setPen(QColor(255, 255, 255, 110));
        const QString label = hz >= 1000.0 ? QStringLiteral("%1k").arg(hz / 1000.0) : QString::number(hz);
        p->drawText(QPointF(x + 3, r.height() - 4), label);
    }
    for (double db : {-12.0, -6.0, 0.0, 6.0, 12.0}) {
        const double y = yFor(db);
        p->setPen(QColor(255, 255, 255, db == 0.0 ? 60 : 24));
        p->drawLine(QPointF(0, y), QPointF(r.width(), y));
        if (db != 0.0) {
            p->setPen(QColor(255, 255, 255, 110));
            p->drawText(QPointF(4, y - 2), QStringLiteral("%1%2").arg(db > 0 ? "+" : "").arg(db));
        }
    }

    if (!m_track)
        return;

    const ChannelPreset preset = m_track->preset();
    const bool enabled = preset.eqEnabled;

    QPainterPath curve;
    const int steps = std::max(64, static_cast<int>(r.width() / 2.0));
    for (int i = 0; i <= steps; ++i) {
        const double x = r.width() * i / steps;
        const double hz = kMinHz * std::pow(kMaxHz / kMinHz, static_cast<double>(i) / steps);
        const double db = enabled ? dsp::ChannelProcessor::eqResponseDb(preset, hz, m_sampleRate) : 0.0;
        const QPointF pt(x, std::clamp(yFor(db), -2.0, r.height() + 2.0));
        if (i == 0)
            curve.moveTo(pt);
        else
            curve.lineTo(pt);
    }

    const QColor color = enabled ? QColor(0xf5, 0xc2, 0x42) : QColor(0x88, 0x88, 0x88);
    QPainterPath fill = curve;
    fill.lineTo(r.width(), yFor(0));
    fill.lineTo(0, yFor(0));
    fill.closeSubpath();
    QColor fillColor = color;
    fillColor.setAlpha(45);
    p->fillPath(fill, fillColor);
    p->setPen(QPen(color, 2.0));
    p->drawPath(curve);
}

} // namespace gb::ui
