#include "LevelMeter.h"

#include <QLinearGradient>
#include <QPainter>

#include <algorithm>
#include <cmath>

namespace gb::ui {

namespace {
constexpr double kMinDb = -60.0;
constexpr double kMaxDb = 6.0;
} // namespace

LevelMeter::LevelMeter(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(false);
}

void LevelMeter::setLevelLeft(double v)
{
    if (v == m_left)
        return;
    m_left = v;
    emit levelsChanged();
    update();
}

void LevelMeter::setLevelRight(double v)
{
    if (v == m_right)
        return;
    m_right = v;
    emit levelsChanged();
    update();
}

void LevelMeter::setVertical(bool v)
{
    if (v == m_vertical)
        return;
    m_vertical = v;
    emit verticalChanged();
    update();
}

double LevelMeter::toScale(double linear)
{
    if (linear <= 1.0e-6)
        return 0.0;
    const double db = 20.0 * std::log10(linear);
    return std::clamp((db - kMinDb) / (kMaxDb - kMinDb), 0.0, 1.0);
}

void LevelMeter::paint(QPainter *p)
{
    const QRectF all(0, 0, width(), height());
    p->fillRect(all, QColor(0x18, 0x18, 0x18));

    const double length = m_vertical ? height() : width();
    const double thickness = m_vertical ? width() : height();
    const double gap = 1.0;
    const double bar = std::max(1.0, (thickness - gap) / 2.0);

    // Colour ramp: green up to -12 dB, yellow up to -3 dB, red above.
    auto scalePos = [](double db) { return (db - kMinDb) / (kMaxDb - kMinDb); };
    QLinearGradient g = m_vertical ? QLinearGradient(0, height(), 0, 0) : QLinearGradient(0, 0, width(), 0);
    g.setColorAt(0.0, QColor(0x3f, 0xb9, 0x4a));
    g.setColorAt(scalePos(-12.0), QColor(0x6c, 0xd8, 0x4c));
    g.setColorAt(scalePos(-6.0), QColor(0xe6, 0xd2, 0x3b));
    g.setColorAt(scalePos(-1.0), QColor(0xf0, 0x8a, 0x2a));
    g.setColorAt(scalePos(0.0), QColor(0xe8, 0x3a, 0x30));
    g.setColorAt(1.0, QColor(0xe8, 0x3a, 0x30));

    const double values[2] = {toScale(m_left), toScale(m_right)};
    for (int i = 0; i < 2; ++i) {
        const double fill = values[i] * length;
        if (fill <= 0.0)
            continue;
        const double offset = i * (bar + gap);
        const QRectF r = m_vertical ? QRectF(offset, height() - fill, bar, fill) : QRectF(0, offset, fill, bar);
        p->fillRect(r, g);
    }

    // 0 dB marker
    const double zero = scalePos(0.0) * length;
    const QColor mark(255, 255, 255, 60);
    if (m_vertical)
        p->fillRect(QRectF(0, height() - zero, width(), 1), mark);
    else
        p->fillRect(QRectF(zero, 0, 1, height()), mark);
}

} // namespace gb::ui
