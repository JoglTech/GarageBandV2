import QtQuick
import QtQuick.Controls
import ThomisGaragenBand

// One track header: icon, name, mute/solo/arm/monitor, volume fader with meter, pan.
Rectangle {
    id: root
    required property AppController app
    required property Track track
    required property int index

    readonly property bool selected: app.selection.track === track
    readonly property int trackCount: app.project.tracks.count

    color: selected ? Theme.headerSelected : Theme.header

    // While being dragged to a new position the header follows the mouse.
    z: reorder.active ? 10 : 0
    opacity: reorder.active ? 0.85 : 1.0
    transform: Translate { y: reorder.active ? reorder.activeTranslation.y : 0 }

    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: Theme.laneSeparator
    }

    TapHandler {
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        onTapped: (eventPoint, button) => {
            root.app.selection.selectTrack(root.track)
            if (button === Qt.RightButton)
                contextMenu.popup()
        }
    }

    // Drag the icon / name area vertically to reorder tracks.
    Item {
        id: grip
        x: 0
        y: 0
        width: buttons.x
        height: parent.height
        DragHandler {
            id: reorder
            target: null
            xAxis.enabled: false
            cursorShape: Qt.ClosedHandCursor
            onActiveChanged: {
                if (active) {
                    root.app.selection.selectTrack(root.track)
                } else {
                    const steps = Math.round(lastTranslation / root.height)
                    if (steps !== 0)
                        root.app.edit.moveTrack(root.track, root.index + steps)
                }
            }
            property real lastTranslation: 0
            onActiveTranslationChanged: if (active) lastTranslation = activeTranslation.y
        }
    }

    // Track type tile
    Rectangle {
        id: tile
        x: 12
        anchors.verticalCenter: parent.verticalCenter
        anchors.verticalCenterOffset: -8
        width: 34
        height: 26
        radius: 5
        color: root.selected ? "#5b9cf0" : "#4a7fc8"
        IconItem {
            anchors.centerIn: parent
            width: 18
            height: 18
            name: "waveform"
            color: "#0f2240"
        }
    }

    // Name (double-click to rename)
    Text {
        id: nameLabel
        visible: !nameEditor.visible
        anchors.left: tile.right
        anchors.leftMargin: 12
        anchors.right: knob.left
        anchors.rightMargin: 8
        y: 14
        text: root.track.name
        color: Theme.text
        font.pixelSize: 14
        elide: Text.ElideRight
        TapHandler {
            onDoubleTapped: nameEditor.begin()
        }
    }
    TextField {
        id: nameEditor
        visible: false
        anchors.left: nameLabel.left
        anchors.right: nameLabel.right
        y: 8
        height: 26
        font.pixelSize: 13
        function begin() {
            text = root.track.name
            visible = true
            forceActiveFocus()
            selectAll()
        }
        onAccepted: {
            root.app.edit.renameTrack(root.track, text)
            visible = false
        }
        onActiveFocusChanged: if (!activeFocus) visible = false
        Keys.onEscapePressed: visible = false
    }

    // Buttons
    Row {
        id: buttons
        anchors.left: nameLabel.left
        y: 38
        spacing: 4

        IconButton {
            implicitWidth: 24
            implicitHeight: 20
            iconName: "mute"
            iconSize: 13
            checked: root.track.muted
            activeBackground: Theme.mute
            activeColor: "#ffffff"
            toolTipText: qsTr("Mute (M)")
            onClicked: root.track.muted = !root.track.muted
        }
        IconButton {
            implicitWidth: 24
            implicitHeight: 20
            iconName: "solo"
            iconSize: 13
            checked: root.track.solo
            activeBackground: Theme.solo
            activeColor: "#2a2000"
            toolTipText: qsTr("Solo (S)")
            onClicked: root.track.solo = !root.track.solo
        }
        IconButton {
            implicitWidth: 24
            implicitHeight: 20
            iconName: "arm"
            iconSize: 11
            iconColor: "#d36a66"
            checked: root.track.armed
            activeBackground: Theme.record
            activeColor: "#ffffff"
            enabled: !root.app.transport.recording
            toolTipText: qsTr("Record Enable")
            onClicked: root.app.inputRouter.toggleArm(root.track)
        }
        IconButton {
            implicitWidth: 24
            implicitHeight: 20
            iconName: "monitor"
            iconSize: 13
            checked: root.track.monitoring
            activeBackground: "#e08a2e"
            activeColor: "#ffffff"
            toolTipText: qsTr("Input Monitoring")
            onClicked: root.track.monitoring = !root.track.monitoring
        }
    }

    DarkSlider {
        id: fader
        anchors.left: buttons.right
        anchors.leftMargin: 14
        anchors.right: knob.left
        anchors.rightMargin: 10
        anchors.verticalCenter: buttons.verticalCenter
        showMeter: true
        meterLeft: root.track.meterLeft
        meterRight: root.track.meterRight
        value: root.track.volume
        toolTipText: qsTr("Volume: %1").arg(root.app.formatDb(root.track.volumeDb))
        onMoved: root.track.volume = value
        onResetRequested: root.track.resetVolume()
    }

    KnobItem {
        id: knob
        anchors.right: parent.right
        anchors.rightMargin: 12
        anchors.verticalCenter: buttons.verticalCenter
        width: 30
        height: 30
        from: -1
        to: 1
        defaultValue: 0
        bipolar: true
        value: root.track.pan
        onMoved: (v) => root.track.pan = Math.abs(v) < 0.02 ? 0 : v
        ToolTip.visible: hovered || pressed
        ToolTip.text: root.track.pan === 0 ? qsTr("Pan: Center")
                                           : qsTr("Pan: %1 %2").arg(Math.round(Math.abs(root.track.pan) * 64))
                                                               .arg(root.track.pan < 0 ? "L" : "R")
    }

    Menu {
        id: contextMenu
        MenuItem {
            text: qsTr("Rename Track")
            onTriggered: nameEditor.begin()
        }
        MenuItem {
            text: qsTr("New Track")
            onTriggered: root.app.edit.addTrack()
        }
        MenuSeparator {}
        MenuItem {
            text: qsTr("Move Track Up")
            enabled: root.index > 0
            onTriggered: root.app.edit.moveTrack(root.track, root.index - 1)
        }
        MenuItem {
            text: qsTr("Move Track Down")
            enabled: root.index < root.trackCount - 1
            onTriggered: root.app.edit.moveTrack(root.track, root.index + 1)
        }
        MenuSeparator {}
        MenuItem {
            text: qsTr("Delete Track")
            onTriggered: root.app.edit.deleteTrack(root.track)
        }
    }
}
