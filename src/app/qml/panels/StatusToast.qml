import QtQuick
import QtQuick.Controls
import ThomisGaragenBand

// Transient message bubble (errors, "saved", export progress).
Item {
    id: root
    required property AppController app

    anchors.horizontalCenter: parent.horizontalCenter
    anchors.bottom: parent.bottom
    anchors.bottomMargin: 24
    width: bubble.width
    height: bubble.height
    z: 100

    Rectangle {
        id: bubble
        visible: root.app.statusMessage.length > 0 || root.app.document.busy
        width: Math.min(620, content.implicitWidth + 32)
        height: content.implicitHeight + 20
        radius: 8
        color: root.app.statusIsError && !root.app.document.busy ? "#5c2321" : "#2d3a50"
        border.color: "#0c0c0c"
        opacity: visible ? 0.97 : 0

        Column {
            id: content
            anchors.centerIn: parent
            spacing: 8
            width: Math.min(588, Math.max(messageText.implicitWidth, progress.visible ? 260 : 0))

            Text {
                id: messageText
                width: parent.width
                text: root.app.document.exporting ? qsTr("Exporting song…")
                                                  : root.app.document.busy ? qsTr("Importing audio…")
                                                                           : root.app.statusMessage
                color: Theme.text
                font.pixelSize: 13
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter
            }
            ProgressBar {
                id: progress
                visible: root.app.document.exporting
                width: parent.width
                from: 0
                to: 1
                value: root.app.document.exportProgress
            }
            Button {
                visible: root.app.document.exporting
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Cancel")
                focusPolicy: Qt.NoFocus
                onClicked: root.app.document.cancelExport()
            }
        }

        TapHandler {
            enabled: !root.app.document.busy
            onTapped: root.app.clearStatus()
        }
    }

    Timer {
        id: hideTimer
        interval: 6000
        onTriggered: root.app.clearStatus()
    }
    Connections {
        target: root.app
        function onStatusMessageChanged() {
            if (root.app.statusMessage.length > 0)
                hideTimer.restart()
        }
    }
}
