import QtQuick
import QtQuick.Controls
import ThomisGaragenBand

// Small on/off switch with an LED, used to bypass Smart Control sections.
AbstractButton {
    id: control
    checkable: true
    focusPolicy: Qt.NoFocus
    implicitWidth: 26
    implicitHeight: 40

    background: Item {
        Rectangle {
            id: led
            anchors.horizontalCenter: parent.horizontalCenter
            y: 0
            width: 10
            height: 10
            radius: 5
            color: control.checked ? "#4ea3ff" : "#1a2233"
            border.color: "#0b1220"
        }
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: led.bottom
            anchors.topMargin: 6
            width: 16
            height: 24
            radius: 8
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#d8d8dc" }
                GradientStop { position: 1.0; color: "#7c7c82" }
            }
            border.color: "#2a2a2e"
            Rectangle {
                width: 10
                height: 10
                radius: 5
                anchors.horizontalCenter: parent.horizontalCenter
                y: control.checked ? 3 : parent.height - height - 3
                color: "#3b3b40"
                Behavior on y { NumberAnimation { duration: 90 } }
            }
        }
    }
    contentItem: Item {}
}
