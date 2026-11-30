import QtQuick
import QtQuick.Controls
import ThomisGaragenBand

// Bottom panel: inspector on the left, Smart Controls / EQ on the right,
// for the selected track or the master bus.
Rectangle {
    id: root
    required property AppController app
    readonly property Track track: app.selection.track

    property int scope: 0   // 0 = Track, 1 = Master
    property int page: 0    // 0 = Controls, 1 = EQ

    color: Theme.panel

    Rectangle { width: parent.width; height: 1; color: Theme.panelBorder }

    Rectangle {
        id: tabBar
        y: 1
        width: parent.width
        height: 32
        color: Theme.panelAlt

        SegmentedTabs {
            anchors.left: parent.left
            anchors.leftMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            model: [qsTr("Track"), qsTr("Master")]
            currentIndex: root.scope
            onActivated: (index) => root.scope = index
        }
        SegmentedTabs {
            visible: root.scope === 0
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.horizontalCenterOffset: inspector.width / 2
            anchors.verticalCenter: parent.verticalCenter
            model: [qsTr("Controls"), qsTr("EQ")]
            currentIndex: root.page
            onActivated: (index) => root.page = index
        }
        Text {
            visible: root.scope === 1
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.horizontalCenterOffset: inspector.width / 2
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("Master Track")
            color: Theme.text
            font.pixelSize: 13
        }
    }

    TrackInspector {
        id: inspector
        anchors.top: tabBar.bottom
        anchors.bottom: parent.bottom
        width: 370
        app: root.app
        track: root.track
        masterMode: root.scope === 1
    }

    Rectangle {
        anchors.left: inspector.right
        anchors.top: tabBar.bottom
        anchors.bottom: parent.bottom
        width: 1
        color: Theme.panelBorder
    }

    Item {
        id: pageArea
        anchors.left: inspector.right
        anchors.leftMargin: 1
        anchors.right: parent.right
        anchors.top: tabBar.bottom
        anchors.bottom: parent.bottom

        Text {
            visible: root.scope === 0 && !root.track
            anchors.centerIn: parent
            text: qsTr("Select a track to see its Smart Controls.")
            color: Theme.textDim
            font.pixelSize: 14
        }

        ControlsPage {
            anchors.fill: parent
            visible: root.scope === 0 && root.page === 0 && root.track !== null
            track: root.track
        }
        EqPage {
            anchors.fill: parent
            visible: root.scope === 0 && root.page === 1 && root.track !== null
            track: root.track
            sampleRate: root.app.project.sampleRate
        }
        MasterPage {
            anchors.fill: parent
            visible: root.scope === 1
            master: root.app.project.master
        }
    }
}
