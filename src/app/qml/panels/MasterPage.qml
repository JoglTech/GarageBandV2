import QtQuick
import QtQuick.Controls
import ThomisGaragenBand

// Master bus Smart Controls: output volume, effect returns, metronome level.
Rectangle {
    id: root
    property MasterChannel master

    gradient: Gradient {
        GradientStop { position: 0.0; color: Theme.smartTop }
        GradientStop { position: 1.0; color: Theme.smartBottom }
    }

    Row {
        anchors.centerIn: parent
        anchors.verticalCenterOffset: 12
        spacing: 22

        Rectangle {
            width: 420
            height: 200
            color: "transparent"
            radius: 4
            border.color: Theme.smartFrame

            Text {
                anchors.bottom: parent.top
                anchors.bottomMargin: 6
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("MASTER")
                color: "#f2f6fc"
                font.pixelSize: 17
                font.letterSpacing: 1
            }

            Row {
                anchors.centerIn: parent
                spacing: 30
                Knob {
                    label: qsTr("Volume")
                    knobSize: 70
                    from: 0; to: 1; defaultValue: root.master ? root.master.unityVolume : 0
                    unit: KnobItem.FaderDb
                    value: root.master ? root.master.volume : 0
                    onMoved: (v) => root.master.volume = v
                }
                Knob {
                    label: qsTr("Ambience")
                    from: 0; to: 1; defaultValue: 0.8
                    unit: KnobItem.Percent
                    value: root.master ? root.master.ambienceReturn : 0
                    onMoved: (v) => root.master.ambienceReturn = v
                }
                Knob {
                    label: qsTr("Reverb")
                    from: 0; to: 1; defaultValue: 0.8
                    unit: KnobItem.Percent
                    value: root.master ? root.master.reverbReturn : 0
                    onMoved: (v) => root.master.reverbReturn = v
                }
                Knob {
                    label: qsTr("Metronome")
                    from: 0; to: 1; defaultValue: 0.6
                    unit: KnobItem.Percent
                    value: root.master ? root.master.metronomeLevel : 0
                    onMoved: (v) => root.master.metronomeLevel = v
                }
            }
        }

        LevelMeter {
            width: 14
            height: 200
            vertical: true
            levelLeft: root.master ? root.master.meterLeft : 0
            levelRight: root.master ? root.master.meterRight : 0
        }
    }
}
