#pragma once

#include <QQuickPaintedItem>
#include <QtQml/qqmlregistration.h>

namespace gb::ui {

/// Stereo peak meter (two thin bars), horizontal or vertical, dB scaled.
class LevelMeter : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(double levelLeft READ levelLeft WRITE setLevelLeft NOTIFY levelsChanged)
    Q_PROPERTY(double levelRight READ levelRight WRITE setLevelRight NOTIFY levelsChanged)
    Q_PROPERTY(bool vertical READ vertical WRITE setVertical NOTIFY verticalChanged)

public:
    explicit LevelMeter(QQuickItem *parent = nullptr);

    double levelLeft() const { return m_left; }
    void setLevelLeft(double v);
    double levelRight() const { return m_right; }
    void setLevelRight(double v);
    bool vertical() const { return m_vertical; }
    void setVertical(bool v);

    /// Maps a linear peak to 0..1 on a -60..+6 dB scale.
    static double toScale(double linear);

    void paint(QPainter *painter) override;

signals:
    void levelsChanged();
    void verticalChanged();

private:
    double m_left = 0.0;
    double m_right = 0.0;
    bool m_vertical = false;
};

} // namespace gb::ui
