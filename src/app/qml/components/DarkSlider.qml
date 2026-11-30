import QtQuick
import QtQuick.Controls
import ThomisGaragenBand

// Horizontal fader in GarageBand style, optionally with a level meter in its groove.
Slider {
    id: control

    property bool showMeter: false
    property real meterLeft: 0
    property real meterRight: 0
    property string toolTipText

    signal resetRequested()

    focusPolicy: Qt.NoFocus
    hoverEnabled: true
    implicitWidth: 140
    implicitHeight: 20

    background: Rectangle {
        x: control.leftPadding
        y: control.topPadding + control.availableHeight / 2 - height / 2
        width: control.availableWidth
        height: control.showMeter ? 12 : 5
        radius: height / 2
        color: "#161617"
        border.color: "#0b0b0b"

        LevelMeter {
            visible: control.showMeter
            anchors.fill: parent
            anchors.margins: 2
            levelLeft: control.meterLeft
            levelRight: control.meterRight
        }
    }

    handle: Rectangle {
        x: control.leftPadding + control.visualPosition * (control.availableWidth - width)
        y: control.topPadding + control.availableHeight / 2 - height / 2
        width: 16
        height: 16
        radius: 8
        color: control.pressed ? "#e0e0e0" : "#b4b4b6"
        border.color: "#2c2c2c"

        TapHandler {
            onDoubleTapped: control.resetRequested()
        }
    }

    ToolTip.visible: (hovered || pressed) && toolTipText.length > 0
    ToolTip.text: toolTipText
    ToolTip.delay: pressed ? 0 : 600
}
