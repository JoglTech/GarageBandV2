import QtQuick
import QtQuick.Controls
import ThomisGaragenBand

// Track headers on the left, ruler + arrangement on the right.
Rectangle {
    id: root
    required property AppController app
    readonly property TimelineController timeline: app.timeline

    readonly property int rulerHeight: 30
    readonly property int headerWidth: 370

    color: Theme.laneEmpty

    // ------------------------------------------------------------------ headers
    Rectangle {
        id: headerColumn
        width: root.headerWidth
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        color: Theme.panel
        z: 1

        Rectangle {
            id: headerBar
            width: parent.width
            height: root.rulerHeight
            color: Theme.ruler
            Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.panelBorder }

            IconButton {
                anchors.left: parent.left
                anchors.leftMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                implicitWidth: 28
                implicitHeight: 20
                iconName: "plus"
                iconSize: 13
                toolTipText: qsTr("New Track (⌥⌘N)")
                onClicked: root.app.edit.addTrack()
            }
            IconButton {
                anchors.right: parent.right
                anchors.rightMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                implicitWidth: 28
                implicitHeight: 20
                iconName: "magnet"
                iconSize: 13
                checked: root.timeline.snapEnabled
                activeBackground: Theme.accent
                activeColor: "#ffffff"
                toolTipText: qsTr("Snap to Grid (G)")
                onClicked: root.timeline.snapEnabled = !root.timeline.snapEnabled
            }
        }

        Item {
            id: headerViewport
            anchors.top: headerBar.bottom
            anchors.bottom: parent.bottom
            anchors.bottomMargin: hScroll.height
            width: parent.width
            clip: true

            Column {
                y: -root.timeline.scrollY
                width: parent.width
                Repeater {
                    model: root.app.project.tracks
                    delegate: TrackHeader {
                        app: root.app
                        width: headerViewport.width
                        height: root.timeline.trackHeight
                    }
                }
            }

            // Empty space below the headers: double-click adds a track.
            TapHandler {
                onDoubleTapped: (eventPoint) => {
                    if (root.timeline.trackIndexAt(eventPoint.position.y) < 0)
                        root.app.edit.addTrack()
                }
            }
            WheelHandler {
                onWheel: (event) => root.timeline.handleWheel(0, event.pixelDelta.y !== 0 ? event.pixelDelta.y
                                                                                          : event.angleDelta.y / 3,
                                                              0, 0)
            }
        }

        Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: Theme.panelBorder }
    }

    // ------------------------------------------------------------------ timeline
    Item {
        id: timelineColumn
        anchors.left: headerColumn.right
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        clip: true

        TimelineRuler {
            id: ruler
            app: root.app
            width: parent.width
            height: root.rulerHeight
        }

        Slider {
            id: zoomSlider
            anchors.right: parent.right
            anchors.rightMargin: 18
            anchors.top: parent.top
            anchors.topMargin: 4
            width: 90
            height: 16
            from: 0
            to: 1
            focusPolicy: Qt.NoFocus
            value: root.timeline.zoom
            onMoved: root.timeline.zoom = value
            z: 2
            ToolTip.visible: hovered
            ToolTip.text: qsTr("Zoom")
            ToolTip.delay: 700
        }

        ArrangementView {
            id: arrangement
            app: root.app
            anchors.top: ruler.bottom
            anchors.left: parent.left
            anchors.right: vScroll.left
            anchors.bottom: hScroll.top
            onWidthChanged: root.timeline.viewportWidth = width
            onHeightChanged: root.timeline.viewportHeight = height
            Component.onCompleted: {
                root.timeline.viewportWidth = width
                root.timeline.viewportHeight = height
            }
            onContextMenuRequested: (x, y, onRegion) => {
                regionMenu.onRegion = onRegion
                regionMenu.popup(arrangement, x, y)
            }

            DropArea {
                anchors.fill: parent
                keys: ["text/uri-list"]
                onEntered: (drag) => drag.accept(Qt.CopyAction)
                onDropped: (drop) => {
                    const index = root.timeline.trackIndexAt(drop.y)
                    root.app.document.importFiles(drop.urls, index >= 0 ? index : -2,
                                                  root.timeline.snap(Math.max(0, root.timeline.xToSample(drop.x))))
                    drop.accept(Qt.CopyAction)
                }
            }
        }

        // Playhead spanning ruler and arrangement
        Item {
            id: playhead
            x: Math.round(root.timeline.playheadX) - width / 2
            width: 13
            height: parent.height - hScroll.height
            visible: root.timeline.playheadX >= -width && root.timeline.playheadX <= arrangement.width + width
            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                y: root.rulerHeight - 4
                width: 1
                height: parent.height - y
                color: root.app.transport.recording ? Theme.record : Theme.playhead
            }
            IconItem {
                anchors.horizontalCenter: parent.horizontalCenter
                y: root.rulerHeight - 15
                width: 13
                height: 13
                name: "playhead"
                color: root.app.transport.recording ? Theme.record : "#c8c8c8"
            }
        }

        ScrollBar {
            id: hScroll
            anchors.left: parent.left
            anchors.right: vScroll.left
            anchors.bottom: parent.bottom
            orientation: Qt.Horizontal
            policy: ScrollBar.AlwaysOn
            size: Math.min(1, root.timeline.viewportWidth / root.timeline.contentWidth)
            position: root.timeline.scrollX / root.timeline.contentWidth
            onPositionChanged: if (pressed || active) root.timeline.scrollX = position * root.timeline.contentWidth
        }

        ScrollBar {
            id: vScroll
            anchors.top: ruler.bottom
            anchors.right: parent.right
            anchors.bottom: hScroll.top
            orientation: Qt.Vertical
            policy: ScrollBar.AsNeeded
            size: Math.min(1, root.timeline.viewportHeight / root.timeline.contentHeight)
            position: root.timeline.scrollY / root.timeline.contentHeight
            onPositionChanged: if (pressed || active) root.timeline.scrollY = position * root.timeline.contentHeight
        }
    }

    RegionGainDialog {
        id: gainDialog
        app: root.app
    }

    Menu {
        id: regionMenu
        property bool onRegion: false
        MenuItem {
            text: qsTr("Split at Playhead")
            enabled: regionMenu.onRegion
            onTriggered: root.app.edit.splitAtPlayhead()
        }
        MenuItem {
            text: qsTr("Cut")
            enabled: regionMenu.onRegion
            onTriggered: root.app.edit.cutSelectedRegion()
        }
        MenuItem {
            text: qsTr("Copy")
            enabled: regionMenu.onRegion
            onTriggered: root.app.edit.copySelectedRegion()
        }
        MenuItem {
            text: qsTr("Paste at Playhead")
            enabled: root.app.edit.canPaste
            onTriggered: root.app.edit.paste()
        }
        MenuItem {
            text: qsTr("Duplicate")
            enabled: regionMenu.onRegion
            onTriggered: root.app.edit.duplicateSelectedRegion()
        }
        MenuSeparator {}
        MenuItem {
            text: qsTr("Region Gain\u2026")
            enabled: regionMenu.onRegion
            onTriggered: gainDialog.open()
        }
        MenuItem {
            text: qsTr("Remove Fades")
            enabled: regionMenu.onRegion
            onTriggered: root.app.edit.removeSelectedFades()
        }
        MenuItem {
            text: qsTr("Select All Regions")
            onTriggered: root.app.selection.selectAllRegions()
        }
        MenuSeparator {}
        MenuItem {
            text: qsTr("Delete")
            enabled: regionMenu.onRegion
            onTriggered: root.app.edit.deleteSelectedRegion()
        }
    }
}
