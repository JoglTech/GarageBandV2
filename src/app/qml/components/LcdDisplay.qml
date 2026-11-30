import QtQuick
import QtQuick.Controls
import ThomisGaragenBand

// The LCD in the control bar: position, tempo, time signature and key.
Rectangle {
    id: root
    required property AppController app

    readonly property TransportController transport: app.transport
    readonly property Project project: app.project

    implicitWidth: 300
    implicitHeight: 46
    radius: 6
    color: Theme.lcd
    border.color: "#000000"

    component Caption: Text {
        color: Theme.textDim
        font.pixelSize: 8
        font.letterSpacing: 0.5
    }

    Row {
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 4

        // ---- Position -----------------------------------------------------
        Item {
            width: 112
            height: parent.height

            Row {
                visible: !root.transport.showClock
                anchors.horizontalCenter: parent.horizontalCenter
                y: 2
                Text {
                    text: root.transport.barPadding
                    color: Theme.lcdDim
                    font.pixelSize: 28
                    font.weight: Font.Light
                }
                Text {
                    text: root.transport.barText + "." + root.transport.beat
                    color: Theme.lcdText
                    font.pixelSize: 28
                    font.weight: Font.Light
                }
            }
            Text {
                visible: root.transport.showClock
                anchors.horizontalCenter: parent.horizontalCenter
                y: 6
                text: root.transport.clockText
                color: Theme.lcdText
                font.pixelSize: 22
                font.weight: Font.Light
            }
            Row {
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 2
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 34
                visible: !root.transport.showClock
                Caption { text: qsTr("BAR") }
                Caption { text: qsTr("BEAT") }
            }
            Caption {
                visible: root.transport.showClock
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 2
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("TIME")
            }
        }

        Rectangle { width: 1; height: parent.height - 12; anchors.verticalCenter: parent.verticalCenter; color: "#2a2a2c" }

        // ---- Tempo (drag vertically or double-click to type) ----------------
        Item {
            width: 70
            height: parent.height

            Text {
                visible: !tempoEditor.visible
                anchors.horizontalCenter: parent.horizontalCenter
                y: 6
                text: root.transport.tempoText
                color: Theme.lcdText
                font.pixelSize: 22
                font.weight: Font.Light
            }
            TextField {
                id: tempoEditor
                visible: false
                anchors.horizontalCenter: parent.horizontalCenter
                y: 4
                width: 58
                height: 26
                font.pixelSize: 16
                horizontalAlignment: Text.AlignHCenter
                validator: DoubleValidator { bottom: 20; top: 300; decimals: 1; notation: DoubleValidator.StandardNotation }
                onAccepted: {
                    root.transport.setTempo(Number(text.replace(",", ".")))
                    visible = false
                }
                onActiveFocusChanged: if (!activeFocus) visible = false
                Keys.onEscapePressed: visible = false
            }
            Caption {
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 2
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("TEMPO")
            }
            MouseArea {
                anchors.fill: parent
                enabled: !tempoEditor.visible
                cursorShape: Qt.SizeVerCursor
                property real startY: 0
                property real startTempo: 0
                onPressed: (mouse) => { startY = mouse.y; startTempo = root.project.tempo }
                onPositionChanged: (mouse) => {
                    if (pressed)
                        root.transport.setTempo(Math.round(startTempo + (startY - mouse.y) / 2))
                }
                onDoubleClicked: {
                    tempoEditor.text = root.transport.tempoText
                    tempoEditor.visible = true
                    tempoEditor.forceActiveFocus()
                    tempoEditor.selectAll()
                }
            }
        }

        Rectangle { width: 1; height: parent.height - 12; anchors.verticalCenter: parent.verticalCenter; color: "#2a2a2c" }

        // ---- Signature & key ------------------------------------------------
        Column {
            width: 66
            anchors.verticalCenter: parent.verticalCenter
            spacing: 1
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: root.transport.timeSignatureText
                color: Theme.lcdText
                font.pixelSize: 14
                MouseArea {
                    anchors.fill: parent
                    anchors.margins: -4
                    onClicked: signatureMenu.popup()
                }
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: root.project.keyName
                color: Theme.lcdText
                font.pixelSize: 14
                MouseArea {
                    anchors.fill: parent
                    anchors.margins: -4
                    onClicked: keyMenu.popup()
                }
            }
        }

        // ---- Display mode ---------------------------------------------------
        IconButton {
            anchors.verticalCenter: parent.verticalCenter
            flat: true
            implicitWidth: 22
            iconName: "chevron-down"
            iconSize: 12
            toolTipText: root.transport.showClock ? qsTr("Show Beats & Project") : qsTr("Show Time")
            onClicked: root.transport.showClock = !root.transport.showClock
        }
    }

    Menu {
        id: signatureMenu
        Instantiator {
            model: root.transport.timeSignatures
            delegate: MenuItem {
                required property string modelData
                text: modelData
                checkable: true
                checked: modelData === root.transport.timeSignatureText
                onTriggered: root.transport.setTimeSignatureText(modelData)
            }
            onObjectAdded: (index, object) => signatureMenu.insertItem(index, object)
            onObjectRemoved: (index, object) => signatureMenu.removeItem(object)
        }
    }

    Menu {
        id: keyMenu
        Instantiator {
            model: root.transport.keyNames
            delegate: MenuItem {
                required property string modelData
                text: modelData
                checkable: true
                checked: modelData === root.project.keyName
                onTriggered: root.transport.setKey(modelData)
            }
            onObjectAdded: (index, object) => keyMenu.insertItem(index, object)
            onObjectRemoved: (index, object) => keyMenu.removeItem(object)
        }
    }
}
