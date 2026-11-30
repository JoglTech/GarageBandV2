import QtQuick
import QtQuick.Controls
import ThomisGaragenBand

// Library: browse patch categories and apply patches to the selected track.
Rectangle {
    id: root
    required property AppController app
    readonly property LibraryController library: app.library

    color: Theme.panel

    Rectangle {
        anchors.right: parent.right
        width: 1
        height: parent.height
        color: Theme.panelBorder
    }

    Column {
        id: top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 12
        spacing: 12

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("Library")
            color: Theme.text
            font.pixelSize: 13
            font.bold: true
        }

        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 150
            height: 110
            radius: 14
            color: root.library.enabled ? "#5b9cf0" : "#3d4b60"
            IconItem {
                anchors.centerIn: parent
                width: 64
                height: 64
                name: "waveform"
                color: "#10213d"
            }
        }

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: root.library.enabled ? root.library.activePatch : qsTr("Select a track")
            color: Theme.text
            font.pixelSize: 13
            elide: Text.ElideRight
        }

        TextField {
            width: parent.width
            placeholderText: qsTr("Search Sounds")
            text: root.library.searchText
            onTextEdited: root.library.searchText = text
            leftPadding: 26
            IconItem {
                anchors.left: parent.left
                anchors.leftMargin: 7
                anchors.verticalCenter: parent.verticalCenter
                width: 13
                height: 13
                name: "search"
                color: Theme.textDim
            }
        }
    }

    // Breadcrumb
    Item {
        id: crumb
        anchors.top: top.bottom
        anchors.topMargin: 8
        anchors.left: parent.left
        anchors.right: parent.right
        height: root.library.atRoot ? 0 : 28
        visible: !root.library.atRoot
        IconButton {
            anchors.left: parent.left
            anchors.leftMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            flat: true
            iconName: "chevron-left"
            iconSize: 12
            implicitWidth: 24
            onClicked: root.library.back()
        }
        Text {
            anchors.centerIn: parent
            text: root.library.categoryName
            color: Theme.textDim
            font.pixelSize: 12
        }
    }

    ListView {
        id: list
        anchors.top: crumb.bottom
        anchors.topMargin: 6
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: footer.top
        clip: true
        model: root.library.items
        enabled: root.library.enabled || root.library.atRoot
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}

        delegate: ItemDelegate {
            id: entry
            required property int index
            required property string modelData
            readonly property bool active: !root.library.atRoot && modelData === root.library.activePatch
            width: ListView.view.width
            height: 26
            focusPolicy: Qt.NoFocus
            highlighted: active
            onClicked: root.library.activate(index)
            background: Rectangle {
                color: entry.active ? Theme.accent : (entry.hovered ? "#3a3a3d" : "transparent")
            }
            contentItem: Item {
                Text {
                    anchors.left: parent.left
                    anchors.leftMargin: 4
                    anchors.right: arrow.left
                    anchors.verticalCenter: parent.verticalCenter
                    text: entry.modelData
                    color: entry.enabled ? Theme.text : Theme.textDim
                    font.pixelSize: 13
                    elide: Text.ElideRight
                }
                IconItem {
                    id: arrow
                    visible: root.library.isCategory(entry.index)
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    width: 11
                    height: 11
                    name: "chevron-right"
                    color: Theme.textDim
                }
            }
        }
    }

    Rectangle {
        id: footer
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 40
        color: Theme.panelAlt
        Button {
            anchors.left: parent.left
            anchors.leftMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("Revert")
            focusPolicy: Qt.NoFocus
            enabled: root.library.enabled
            onClicked: root.library.revert()
            ToolTip.visible: hovered
            ToolTip.text: qsTr("Restore the patch settings of the selected track")
            ToolTip.delay: 700
        }
    }
}
