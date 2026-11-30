import QtQuick
import QtQuick.Controls
import ThomisGaragenBand

// Smart Controls for an audio track: Compressor, EQ and Sends.
Rectangle {
    id: root
    property Track track

    gradient: Gradient {
        GradientStop { position: 0.0; color: Theme.smartTop }
        GradientStop { position: 1.0; color: Theme.smartBottom }
    }

    component GroupFrame: Rectangle {
        property string title
        default property alias content: body.data
        color: "transparent"
        radius: 4
        border.color: Theme.smartFrame
        border.width: 1
        Text {
            anchors.bottom: parent.top
            anchors.bottomMargin: 6
            anchors.horizontalCenter: parent.horizontalCenter
            text: parent.title
            color: "#f2f6fc"
            font.pixelSize: 17
            font.letterSpacing: 1
        }
        Item {
            id: body
            anchors.fill: parent
            anchors.margins: 12
        }
    }

    Row {
        anchors.centerIn: parent
        anchors.verticalCenterOffset: 12
        spacing: 22
        visible: root.track !== null

        // ------------------------------------------------------------ Compressor
        GroupFrame {
            title: qsTr("COMPRESSOR")
            width: 160
            height: 230

            Knob {
                id: amount
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.horizontalCenterOffset: -14
                label: qsTr("Amount")
                knobSize: 76
                from: 0
                to: 1
                defaultValue: 0.25
                unit: KnobItem.Percent
                enabled: root.track ? root.track.compressorEnabled : false
                value: root.track ? root.track.compressorAmount : 0
                onMoved: (v) => root.track.compressorAmount = v
            }

            // Gain reduction LEDs (2 dB per LED)
            Column {
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.topMargin: 4
                spacing: 4
                Repeater {
                    model: 10
                    delegate: Rectangle {
                        required property int index
                        width: 9
                        height: 9
                        radius: 4.5
                        readonly property bool lit: root.track !== null && root.track.compressorEnabled
                                                    && root.track.gainReductionDb >= (10 - index) * 2 - 1
                        color: lit ? (index < 3 ? "#ff8a3d" : "#ffd75a") : "#0b0f18"
                        border.color: "#05070c"
                    }
                }
            }

            ToggleSwitch {
                anchors.bottom: parent.bottom
                anchors.horizontalCenter: amount.horizontalCenter
                checked: root.track ? root.track.compressorEnabled : false
                onClicked: root.track.compressorEnabled = !root.track.compressorEnabled
            }
        }

        // ------------------------------------------------------------ EQ
        GroupFrame {
            title: qsTr("EQ")
            width: 330
            height: 230

            ToggleSwitch {
                anchors.left: parent.left
                anchors.leftMargin: 14
                anchors.bottom: parent.bottom
                checked: root.track ? root.track.eqEnabled : false
                onClicked: root.track.eqEnabled = !root.track.eqEnabled
            }

            Grid {
                anchors.horizontalCenter: parent.horizontalCenter
                columns: 3
                columnSpacing: 26
                rowSpacing: 12
                enabled: root.track ? root.track.eqEnabled : false

                Knob {
                    label: qsTr("Low")
                    from: -12; to: 12; defaultValue: 0; bipolar: true
                    unit: KnobItem.Decibel
                    value: root.track ? root.track.eqLowDb : 0
                    onMoved: (v) => root.track.eqLowDb = v
                }
                Knob {
                    label: qsTr("Mid")
                    from: -12; to: 12; defaultValue: 0; bipolar: true
                    unit: KnobItem.Decibel
                    value: root.track ? root.track.eqMidDb : 0
                    onMoved: (v) => root.track.eqMidDb = v
                }
                Knob {
                    label: qsTr("High")
                    from: -12; to: 12; defaultValue: 0; bipolar: true
                    unit: KnobItem.Decibel
                    value: root.track ? root.track.eqHighDb : 0
                    onMoved: (v) => root.track.eqHighDb = v
                }
                Item { width: 56; height: 1 } // the bypass switch sits here (outside the disabled grid)
                Knob {
                    label: qsTr("Mid Freq")
                    from: 200; to: 8000; defaultValue: 1000; logarithmic: true
                    unit: KnobItem.Hertz
                    value: root.track ? root.track.eqMidFrequency : 1000
                    onMoved: (v) => root.track.eqMidFrequency = v
                }
                Knob {
                    label: qsTr("Low Cut")
                    from: 20; to: 500; defaultValue: 20; logarithmic: true
                    unit: KnobItem.Hertz
                    value: root.track ? root.track.lowCutFrequency : 20
                    onMoved: (v) => root.track.lowCutFrequency = v < 21 ? 20 : v
                }
            }
        }

        // ------------------------------------------------------------ Sends
        GroupFrame {
            title: qsTr("SENDS")
            width: 120
            height: 230

            Column {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 12
                Knob {
                    label: qsTr("Ambience")
                    from: 0; to: 1; defaultValue: 0.15
                    unit: KnobItem.Percent
                    value: root.track ? root.track.ambienceSend : 0
                    onMoved: (v) => root.track.ambienceSend = v
                }
                Knob {
                    label: qsTr("Reverb")
                    from: 0; to: 1; defaultValue: 0.1
                    unit: KnobItem.Percent
                    value: root.track ? root.track.reverbSend : 0
                    onMoved: (v) => root.track.reverbSend = v
                }
            }
        }
    }
}
