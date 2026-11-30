#pragma once

#include <QColor>
#include <QObject>
#include <QtQml/qqmlregistration.h>

namespace gb::ui {

/// Central colour palette, shared by the C++ painted items and QML (QML singleton).
class Theme : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QColor window MEMBER window CONSTANT)
    Q_PROPERTY(QColor toolbar MEMBER toolbar CONSTANT)
    Q_PROPERTY(QColor toolbarBorder MEMBER toolbarBorder CONSTANT)
    Q_PROPERTY(QColor panel MEMBER panel CONSTANT)
    Q_PROPERTY(QColor panelAlt MEMBER panelAlt CONSTANT)
    Q_PROPERTY(QColor panelBorder MEMBER panelBorder CONSTANT)
    Q_PROPERTY(QColor header MEMBER header CONSTANT)
    Q_PROPERTY(QColor headerSelected MEMBER headerSelected CONSTANT)
    Q_PROPERTY(QColor lane MEMBER lane CONSTANT)
    Q_PROPERTY(QColor laneSelected MEMBER laneSelected CONSTANT)
    Q_PROPERTY(QColor laneEmpty MEMBER laneEmpty CONSTANT)
    Q_PROPERTY(QColor ruler MEMBER ruler CONSTANT)
    Q_PROPERTY(QColor text MEMBER text CONSTANT)
    Q_PROPERTY(QColor textDim MEMBER textDim CONSTANT)
    Q_PROPERTY(QColor textDark MEMBER textDark CONSTANT)
    Q_PROPERTY(QColor accent MEMBER accent CONSTANT)
    Q_PROPERTY(QColor accentLight MEMBER accentLight CONSTANT)
    Q_PROPERTY(QColor record MEMBER record CONSTANT)
    Q_PROPERTY(QColor cycle MEMBER cycle CONSTANT)
    Q_PROPERTY(QColor mute MEMBER mute CONSTANT)
    Q_PROPERTY(QColor solo MEMBER solo CONSTANT)
    Q_PROPERTY(QColor lcd MEMBER lcd CONSTANT)
    Q_PROPERTY(QColor lcdText MEMBER lcdText CONSTANT)
    Q_PROPERTY(QColor lcdDim MEMBER lcdDim CONSTANT)
    Q_PROPERTY(QColor smartTop MEMBER smartTop CONSTANT)
    Q_PROPERTY(QColor smartBottom MEMBER smartBottom CONSTANT)
    Q_PROPERTY(QColor smartFrame MEMBER smartFrame CONSTANT)
    Q_PROPERTY(QColor playhead MEMBER playhead CONSTANT)
    Q_PROPERTY(QColor meterGreen MEMBER meterGreen CONSTANT)
    Q_PROPERTY(QColor laneSeparator MEMBER laneSeparator CONSTANT)

public:
    explicit Theme(QObject *parent = nullptr)
        : QObject(parent)
    {
    }

    // Static access for C++ items.
    static const Theme &palette()
    {
        static const Theme instance;
        return instance;
    }

    QColor window{0x1e, 0x1e, 0x1e};
    QColor toolbar{0x3a, 0x3a, 0x3c};
    QColor toolbarBorder{0x16, 0x16, 0x16};
    QColor panel{0x2a, 0x2a, 0x2a};
    QColor panelAlt{0x33, 0x33, 0x33};
    QColor panelBorder{0x14, 0x14, 0x14};
    QColor header{0x40, 0x40, 0x40};
    QColor headerSelected{0x5a, 0x5a, 0x5c};
    QColor lane{0x2c, 0x2c, 0x2c};
    QColor laneSelected{0x34, 0x34, 0x36};
    QColor laneEmpty{0x24, 0x24, 0x24};
    QColor ruler{0x3a, 0x3a, 0x3a};
    QColor text{0xe6, 0xe6, 0xe6};
    QColor textDim{0x9a, 0x9a, 0x9a};
    QColor textDark{0x1c, 0x2b, 0x40};
    QColor accent{0x2f, 0x7c, 0xf6};
    QColor accentLight{0x6d, 0xa8, 0xff};
    QColor record{0xe5, 0x3b, 0x35};
    QColor cycle{0xe3, 0xb9, 0x3d};
    QColor mute{0x4a, 0x9a, 0xf0};
    QColor solo{0xf2, 0xc2, 0x3c};
    QColor lcd{0x16, 0x16, 0x18};
    QColor lcdText{0xf0, 0xf0, 0xf0};
    QColor lcdDim{0x55, 0x55, 0x58};
    QColor smartTop{0x3a, 0x62, 0xa8};
    QColor smartBottom{0x23, 0x3c, 0x6c};
    QColor smartFrame{0xa9, 0xc0, 0xe6};
    QColor playhead{0xf2, 0xf2, 0xf2};
    QColor meterGreen{0x5a, 0xd2, 0x5a};

    // Region colours (C++ only)
    QColor regionBody{0x3d, 0x6a, 0xb0};
    QColor regionBodySelected{0x4a, 0x7a, 0xc4};
    QColor regionHeader{0x55, 0x80, 0xc4};
    QColor regionHeaderSelected{0xb8, 0xd0, 0xf2};
    QColor regionBorder{0x24, 0x47, 0x80};
    QColor regionWave{0xcf, 0xdf, 0xf6};
    QColor regionWaveSelected{0xee, 0xf4, 0xfd};
    QColor recordBody{0xa9, 0x2f, 0x2b};
    QColor recordHeader{0xd9, 0x5a, 0x55};
    QColor gridBar{0x40, 0x40, 0x40};
    QColor gridBeat{0x33, 0x33, 0x33};
    QColor laneSeparator{0x1c, 0x1c, 0x1c};
};

} // namespace gb::ui
