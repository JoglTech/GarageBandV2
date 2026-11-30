import QtQuick
import QtQuick.Controls
import ThomisGaragenBand

// EQ page: frequency response curve plus the EQ controls.
Rectangle {
    id: root
    property Track track
    property real sampleRate: 48000

    gradient: Gradient {
        GradientStop { position: 0.0; color: Theme.smartTop }
        GradientStop { position: 1.0; color: Theme.smartBottom }
    }

    EqCurveView {
        id: curve
        anchors.left: parent.left
        anchors.right: knobs.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.margins: 18
        track: root.track
        sampleRate: root.sampleRate
    }

    Column {
        id: knobs
        anchors.right: parent.right
        anchors.rightMargin: 18
        anchors.verticalCenter: parent.verticalCenter
        spacing: 10

        Row {
            spacing: 8
            IconButton {
                anchors.verticalCenter: parent.verticalCenter
                implicitWidth: 26
                implicitHeight: 22
                iconName: "power"
                iconSize: 12
                checked: root.track ? root.track.eqEnabled : false
                activeBackground: Theme.accent
                activeColor: "#ffffff"
                onClicked: root.track.eqEnabled = !root.track.eqEnabled
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Channel EQ")
                color: "#f2f6fc"
                font.pixelSize: 14
            }
        }

        Grid {
            columns: 3
            columnSpacing: 14
            rowSpacing: 8
            enabled: root.track ? root.track.eqEnabled : false

            Knob {
                knobSize: 44
                label: qsTr("Low")
                from: -12; to: 12; defaultValue: 0; bipolar: true
                unit: KnobItem.Decibel
                value: root.track ? root.track.eqLowDb : 0
                onMoved: (v) => root.track.eqLowDb = v
            }
            Knob {
                knobSize: 44
                label: qsTr("Mid")
                from: -12; to: 12; defaultValue: 0; bipolar: true
                unit: KnobItem.Decibel
                value: root.track ? root.track.eqMidDb : 0
                onMoved: (v) => root.track.eqMidDb = v
            }
            Knob {
                knobSize: 44
                label: qsTr("High")
                from: -12; to: 12; defaultValue: 0; bipolar: true
                unit: KnobItem.Decibel
                value: root.track ? root.track.eqHighDb : 0
                onMoved: (v) => root.track.eqHighDb = v
            }
            Knob {
                knobSize: 44
                label: qsTr("Mid Freq")
                from: 200; to: 8000; defaultValue: 1000; logarithmic: true
                unit: KnobItem.Hertz
                value: root.track ? root.track.eqMidFrequency : 1000
                onMoved: (v) => root.track.eqMidFrequency = v
            }
            Knob {
                knobSize: 44
                label: qsTr("Low Cut")
                from: 20; to: 500; defaultValue: 20; logarithmic: true
                unit: KnobItem.Hertz
                value: root.track ? root.track.lowCutFrequency : 20
                onMoved: (v) => root.track.lowCutFrequency = v < 21 ? 20 : v
            }
        }
    }
}
