#pragma once

#include "model/Track.h"

#include <QPointer>
#include <QQuickPaintedItem>
#include <QtQml/qqmlregistration.h>

namespace gb::ui {

/// Frequency-response display of a track's channel EQ (low cut + 3 bands).
class EqCurveView : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(gb::Track *track READ track WRITE setTrack NOTIFY trackChanged)
    Q_PROPERTY(double sampleRate READ sampleRate WRITE setSampleRate NOTIFY sampleRateChanged)

public:
    explicit EqCurveView(QQuickItem *parent = nullptr);

    Track *track() const { return m_track; }
    void setTrack(Track *track);
    double sampleRate() const { return m_sampleRate; }
    void setSampleRate(double rate);

    void paint(QPainter *painter) override;

signals:
    void trackChanged();
    void sampleRateChanged();

private:
    QPointer<Track> m_track;
    QMetaObject::Connection m_connection;
    double m_sampleRate = 48000.0;
};

} // namespace gb::ui
