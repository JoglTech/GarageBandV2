import QtQuick
import QtQuick.Controls
import ThomisGaragenBand

// Toolbar / header button showing a tinted SVG icon or a short text label.
AbstractButton {
    id: control

    property string iconName
    property string label
    property int iconSize: 16
    property color iconColor: Theme.text
    property color activeColor: Theme.accentLight
    property color activeBackground: "transparent"
    property bool flat: false
    property string toolTipText

    focusPolicy: Qt.NoFocus
    hoverEnabled: true
    implicitWidth: label.length > 0 ? labelText.implicitWidth + 16 : 34
    implicitHeight: 26

    background: Rectangle {
        radius: 5
        opacity: control.enabled ? 1.0 : 0.45
        color: {
            if (control.checked && control.activeBackground.a > 0)
                return control.activeBackground
            if (control.down)
                return "#252527"
            if (control.flat)
                return control.hovered ? "#3c3c3f" : "transparent"
            return control.hovered ? "#545458" : "#48484b"
        }
        border.color: control.flat ? "transparent" : "#202022"
    }

    contentItem: Item {
        IconItem {
            visible: control.label.length === 0
            anchors.centerIn: parent
            width: control.iconSize
            height: control.iconSize
            name: control.iconName
            color: !control.enabled ? Theme.textDim
                                    : control.checked ? control.activeColor : control.iconColor
        }
        Text {
            id: labelText
            visible: control.label.length > 0
            anchors.centerIn: parent
            text: control.label
            font.pixelSize: 11
            font.bold: true
            color: !control.enabled ? Theme.textDim
                                    : control.checked ? control.activeColor : control.iconColor
        }
    }

    ToolTip.visible: hovered && toolTipText.length > 0
    ToolTip.text: toolTipText
    ToolTip.delay: 700
}
