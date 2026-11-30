import QtQuick
import QtQuick.Controls
import ThomisGaragenBand

// Labelled knob. Bind `value` to the model and write the model in onMoved.
Item {
    id: root

    property string label
    property real knobSize: 56
    property alias value: knob.value
    property alias from: knob.from
    property alias to: knob.to
    property alias defaultValue: knob.defaultValue
    property alias logarithmic: knob.logarithmic
    property alias bipolar: knob.bipolar
    property alias unit: knob.unit
    property color labelColor: "#e8eef8"

    signal moved(real value)

    implicitWidth: Math.max(knobSize, caption.implicitWidth)
    implicitHeight: caption.implicitHeight + 4 + knobSize

    Text {
        id: caption
        anchors.horizontalCenter: parent.horizontalCenter
        text: root.label
        color: root.enabled ? root.labelColor : "#8090a8"
        font.pixelSize: 11
        font.capitalization: Font.AllUppercase
    }

    KnobItem {
        id: knob
        anchors.top: caption.bottom
        anchors.topMargin: 4
        anchors.horizontalCenter: parent.horizontalCenter
        width: root.knobSize
        height: root.knobSize
        enabled: root.enabled
        onMoved: (v) => root.moved(v)
    }

    ToolTip {
        parent: knob
        visible: knob.hovered || knob.pressed
        text: knob.displayText
        delay: knob.pressed ? 0 : 400
    }
}
