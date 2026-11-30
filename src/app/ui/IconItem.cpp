#include "IconItem.h"

#include <QImage>
#include <QPainter>
#include <QQuickWindow>
#include <QSvgRenderer>

#include <cmath>

namespace gb::ui {

IconItem::IconItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
}

IconItem::~IconItem() = default;

void IconItem::setName(const QString &name)
{
    if (name == m_name)
        return;
    m_name = name;
    m_renderer = std::make_unique<QSvgRenderer>(QStringLiteral(":/qt/qml/ThomisGaragenBand/icons/%1.svg").arg(name));
    if (!m_renderer->isValid())
        qWarning("IconItem: unknown icon \"%s\"", qPrintable(name));
    emit nameChanged();
    update();
}

void IconItem::setColor(const QColor &color)
{
    if (color == m_color)
        return;
    m_color = color;
    emit colorChanged();
    update();
}

void IconItem::paint(QPainter *p)
{
    if (!m_renderer || !m_renderer->isValid() || width() <= 0 || height() <= 0)
        return;

    // Render at device resolution into an image, then tint via SourceIn.
    const qreal dpr = window() ? window()->effectiveDevicePixelRatio() : 1.0;
    const QSize pixelSize(static_cast<int>(std::ceil(width() * dpr)), static_cast<int>(std::ceil(height() * dpr)));
    QImage image(pixelSize, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    {
        QPainter ip(&image);
        ip.setRenderHint(QPainter::Antialiasing, true);
        QSizeF svgSize = m_renderer->defaultSize();
        svgSize.scale(pixelSize, Qt::KeepAspectRatio);
        const QRectF target((pixelSize.width() - svgSize.width()) / 2.0, (pixelSize.height() - svgSize.height()) / 2.0,
                            svgSize.width(), svgSize.height());
        m_renderer->render(&ip, target);
        ip.setCompositionMode(QPainter::CompositionMode_SourceIn);
        ip.fillRect(image.rect(), m_color);
    }
    image.setDevicePixelRatio(dpr);
    p->drawImage(QRectF(0, 0, width(), height()), image);
}

} // namespace gb::ui
