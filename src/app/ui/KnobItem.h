#pragma once

#include <QQuickPaintedItem>
#include <QtQml/qqmlregistration.h>

namespace gb::ui {

/// Rotary knob in the style of GarageBand's Smart Controls.
///
/// The knob never writes its own value: user gestures emit moved(newValue) and the
/// owner writes the model, whose change flows back through the `value` binding.
/// This keeps the model the single source of truth (no binding loops).
class KnobItem : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(double value READ value WRITE setValue NOTIFY valueChanged)
    Q_PROPERTY(double from READ from WRITE setFrom NOTIFY rangeChanged)
    Q_PROPERTY(double to READ to WRITE setTo NOTIFY rangeChanged)
    Q_PROPERTY(double defaultValue READ defaultValue WRITE setDefaultValue NOTIFY rangeChanged)
    Q_PROPERTY(bool logarithmic READ logarithmic WRITE setLogarithmic NOTIFY rangeChanged)
    Q_PROPERTY(bool bipolar READ bipolar WRITE setBipolar NOTIFY rangeChanged)
    Q_PROPERTY(Unit unit READ unit WRITE setUnit NOTIFY rangeChanged)
    Q_PROPERTY(QString displayText READ displayText NOTIFY valueChanged)
    Q_PROPERTY(bool pressed READ isPressed NOTIFY pressedChanged)
    Q_PROPERTY(bool hovered READ isHovered NOTIFY hoveredChanged)

public:
    enum class Unit { None, Percent, Decibel, Hertz, FaderDb };
    Q_ENUM(Unit)

    explicit KnobItem(QQuickItem *parent = nullptr);

    double value() const { return m_value; }
    void setValue(double v);
    double from() const { return m_from; }
    void setFrom(double v);
    double to() const { return m_to; }
    void setTo(double v);
    double defaultValue() const { return m_default; }
    void setDefaultValue(double v);
    bool logarithmic() const { return m_log; }
    void setLogarithmic(bool v);
    bool bipolar() const { return m_bipolar; }
    void setBipolar(bool v);
    Unit unit() const { return m_unit; }
    void setUnit(Unit u);
    QString displayText() const;
    bool isPressed() const { return m_pressed; }
    bool isHovered() const { return m_hovered; }

    double normalized() const;
    double valueFromNormalized(double norm) const;

    void paint(QPainter *painter) override;

signals:
    void valueChanged();
    void rangeChanged();
    void pressedChanged();
    void hoveredChanged();
    /// The user changed the knob to @p value.
    void moved(double value);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void hoverEnterEvent(QHoverEvent *event) override;
    void hoverLeaveEvent(QHoverEvent *event) override;

private:
    void emitNormalized(double norm);

    double m_value = 0.0;
    double m_from = 0.0;
    double m_to = 1.0;
    double m_default = 0.0;
    bool m_log = false;
    bool m_bipolar = false;
    Unit m_unit = Unit::None;
    bool m_pressed = false;
    bool m_hovered = false;
    QPointF m_pressPos;
    double m_pressNorm = 0.0;
};

} // namespace gb::ui
