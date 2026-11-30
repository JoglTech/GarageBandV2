#pragma once

#include "controllers/AppController.h"

#include <QPointer>
#include <QQuickPaintedItem>
#include <QtQml/qqmlregistration.h>

namespace gb::ui {

/// Bar ruler with cycle area. Lower part: click/drag to move the playhead.
/// Upper strip: drag to define the cycle range, drag inside it to move it.
class TimelineRuler : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(gb::AppController *app READ app WRITE setApp NOTIFY appChanged)

public:
    explicit TimelineRuler(QQuickItem *parent = nullptr);

    AppController *app() const { return m_app; }
    void setApp(AppController *app);
    void paint(QPainter *painter) override;

    static constexpr double kCycleStripHeight = 11.0;

signals:
    void appChanged();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    enum class Mode { None, Seek, CreateCycle, MoveCycle };

    QPointer<AppController> m_app;
    QList<QMetaObject::Connection> m_connections;
    Mode m_mode = Mode::None;
    qint64 m_anchorSample = 0;
    qint64 m_cycleStartAtPress = 0;
    qint64 m_cycleLengthAtPress = 0;
};

} // namespace gb::ui
