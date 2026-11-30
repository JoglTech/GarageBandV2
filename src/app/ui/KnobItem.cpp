#include "KnobItem.h"

#include "dsp/DspMath.h"

#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace gb::ui {

namespace {
constexpr double kStartAngle = -135.0; // degrees, 0 = up, clockwise positive
constexpr double kSweep = 270.0;
constexpr double kPixelsForFullRange = 180.0;

QPointF polar(const QPointF &center, double radius, double degrees)
{
    const double rad = (degrees - 90.0) * std::numbers::pi / 180.0;
    return center + QPointF(std::cos(rad) * radius, std::sin(rad) * radius);
}
} // namespace

KnobItem::KnobItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAcceptedMouseButtons(Qt::LeftButton);
    setAcceptHoverEvents(true);
    setAntialiasing(true);
    connect(this, &QQuickItem::enabledChanged, this, [this] { update(); });
}

void KnobItem::setValue(double v)
{
    if (qFuzzyCompare(v + 1.0, m_value + 1.0))
        return;
    m_value = v;
    emit valueChanged();
    update();
}

void KnobItem::setFrom(double v)
{
    if (v == m_from)
        return;
    m_from = v;
    emit rangeChanged();
    emit valueChanged();
    update();
}

void KnobItem::setTo(double v)
{
    if (v == m_to)
        return;
    m_to = v;
    emit rangeChanged();
    emit valueChanged();
    update();
}

void KnobItem::setDefaultValue(double v)
{
    if (v == m_default)
        return;
    m_default = v;
    emit rangeChanged();
}

void KnobItem::setLogarithmic(bool v)
{
    if (v == m_log)
        return;
    m_log = v;
    emit rangeChanged();
    update();
}

void KnobItem::setBipolar(bool v)
{
    if (v == m_bipolar)
        return;
    m_bipolar = v;
    emit rangeChanged();
    update();
}

void KnobItem::setUnit(Unit u)
{
    if (u == m_unit)
        return;
    m_unit = u;
    emit rangeChanged();
    emit valueChanged();
}

double KnobItem::normalized() const
{
    if (m_to == m_from)
        return 0.0;
    if (m_log && m_from > 0.0 && m_to > 0.0) {
        const double v = std::clamp(m_value, std::min(m_from, m_to), std::max(m_from, m_to));
        return std::log(v / m_from) / std::log(m_to / m_from);
    }
    return std::clamp((m_value - m_from) / (m_to - m_from), 0.0, 1.0);
}

double KnobItem::valueFromNormalized(double norm) const
{
    norm = std::clamp(norm, 0.0, 1.0);
    if (m_log && m_from > 0.0 && m_to > 0.0)
        return m_from * std::pow(m_to / m_from, norm);
    return m_from + norm * (m_to - m_from);
}

QString KnobItem::displayText() const
{
    switch (m_unit) {
    case Unit::Percent:
        return QStringLiteral("%1 %").arg(std::lround(normalized() * 100.0));
    case Unit::Decibel:
        return QStringLiteral("%1%2 dB").arg(m_value > 0.05 ? QStringLiteral("+") : QString()).arg(m_value, 0, 'f', 1);
    case Unit::Hertz:
        if (m_value >= 1000.0)
            return QStringLiteral("%1 kHz").arg(m_value / 1000.0, 0, 'f', 2);
        return QStringLiteral("%1 Hz").arg(std::lround(m_value));
    case Unit::FaderDb: {
        const float gain = dsp::Fader::positionToGain(static_cast<float>(m_value));
        if (gain <= 1.0e-6f)
            return QStringLiteral("-\u221E dB");
        const double db = dsp::gainToDb(gain);
        return QStringLiteral("%1%2 dB").arg(db > 0.05 ? QStringLiteral("+") : QString()).arg(db, 0, 'f', 1);
    }
    case Unit::None:
        break;
    }
    return QString::number(m_value, 'f', 2);
}

void KnobItem::emitNormalized(double norm)
{
    const double v = valueFromNormalized(norm);
    if (!qFuzzyCompare(v + 1.0, m_value + 1.0))
        emit moved(v);
}

void KnobItem::paint(QPainter *p)
{
    const double size = std::min(width(), height());
    const QPointF c(width() / 2.0, height() / 2.0);
    const double outer = size / 2.0 - 1.0;
    const double bodyR = outer * 0.74;
    const double norm = normalized();
    const double angle = kStartAngle + norm * kSweep;
    const QColor tick = isEnabled() ? QColor(230, 236, 246, 200) : QColor(230, 236, 246, 80);

    p->setRenderHint(QPainter::Antialiasing, true);

    // Scale ticks
    p->setPen(QPen(tick, std::max(1.0, size / 48.0), Qt::SolidLine, Qt::RoundCap));
    for (int i = 0; i <= 10; ++i) {
        const double a = kStartAngle + kSweep * i / 10.0;
        p->drawLine(polar(c, outer * 0.86, a), polar(c, outer, a));
    }

    // Value arc for bipolar knobs (shows deviation from centre)
    if (m_bipolar && std::abs(norm - 0.5) > 0.005) {
        const double startDeg = 0.0; // top
        const double spanDeg = (norm - 0.5) * kSweep;
        QRectF arcRect(c.x() - outer * 0.93, c.y() - outer * 0.93, outer * 1.86, outer * 1.86);
        p->setPen(QPen(QColor(255, 255, 255, 170), std::max(1.5, size / 30.0), Qt::SolidLine, Qt::FlatCap));
        // Qt angles: 0 = 3 o'clock, counter-clockwise positive, in 1/16 degrees.
        p->drawArc(arcRect, static_cast<int>((90.0 - startDeg) * 16.0), static_cast<int>(-spanDeg * 16.0));
    }

    // Shadow
    p->setPen(Qt::NoPen);
    p->setBrush(QColor(0, 0, 0, 90));
    p->drawEllipse(c + QPointF(0, size * 0.03), bodyR * 1.04, bodyR * 1.04);

    // Body
    QRadialGradient g(c - QPointF(bodyR * 0.35, bodyR * 0.45), bodyR * 1.6);
    g.setColorAt(0.0, QColor(0x58, 0x58, 0x5c));
    g.setColorAt(0.45, QColor(0x22, 0x22, 0x25));
    g.setColorAt(1.0, QColor(0x05, 0x05, 0x06));
    p->setBrush(g);
    p->setPen(QPen(QColor(0, 0, 0, 200), 1.0));
    p->drawEllipse(c, bodyR, bodyR);

    // Grip ring
    p->setBrush(Qt::NoBrush);
    p->setPen(QPen(QColor(255, 255, 255, 25), 1.0));
    p->drawEllipse(c, bodyR * 0.82, bodyR * 0.82);

    // Indicator
    const QColor indicator = isEnabled() ? QColor(0xf4, 0xf4, 0xf4) : QColor(0x90, 0x90, 0x90);
    p->setPen(QPen(indicator, std::max(1.5, size / 22.0), Qt::SolidLine, Qt::RoundCap));
    p->drawLine(polar(c, bodyR * 0.25, angle), polar(c, bodyR * 0.92, angle));
}

void KnobItem::mousePressEvent(QMouseEvent *event)
{
    m_pressPos = event->position();
    m_pressNorm = normalized();
    m_pressed = true;
    emit pressedChanged();
    event->accept();
}

void KnobItem::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_pressed)
        return;
    const QPointF d = event->position() - m_pressPos;
    const double fine = event->modifiers().testFlag(Qt::ShiftModifier) ? 0.2 : 1.0;
    // Up/right increases.
    emitNormalized(m_pressNorm + (d.x() - d.y()) / kPixelsForFullRange * fine);
    event->accept();
}

void KnobItem::mouseReleaseEvent(QMouseEvent *event)
{
    m_pressed = false;
    emit pressedChanged();
    event->accept();
}

void KnobItem::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (!qFuzzyCompare(m_default + 1.0, m_value + 1.0))
        emit moved(m_default);
    event->accept();
}

void KnobItem::wheelEvent(QWheelEvent *event)
{
    QPointF delta = event->pixelDelta();
    if (delta.isNull())
        delta = QPointF(event->angleDelta()) / 8.0;
    const double step = (delta.y() + delta.x()) / 300.0;
    emitNormalized(normalized() + step);
    event->accept();
}

void KnobItem::hoverEnterEvent(QHoverEvent *)
{
    m_hovered = true;
    emit hoveredChanged();
}

void KnobItem::hoverLeaveEvent(QHoverEvent *)
{
    m_hovered = false;
    emit hoveredChanged();
}

} // namespace gb::ui
