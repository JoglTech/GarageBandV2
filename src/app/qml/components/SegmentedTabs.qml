import QtQuick
import QtQuick.Controls
import ThomisGaragenBand

// Segmented control ("Track | Master").
Row {
    id: root
    property var model: []
    property int currentIndex: 0
    signal activated(int index)

    spacing: 2

    Repeater {
        model: root.model
        delegate: AbstractButton {
            id: tab
            required property int index
            required property string modelData
            focusPolicy: Qt.NoFocus
            implicitWidth: Math.max(80, tabText.implicitWidth + 24)
            implicitHeight: 22
            onClicked: root.activated(index)
            background: Rectangle {
                radius: 4
                color: tab.index === root.currentIndex ? Theme.accent : (tab.hovered ? "#3e3e42" : "transparent")
            }
            contentItem: Text {
                id: tabText
                text: tab.modelData
                color: Theme.text
                font.pixelSize: 13
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
        }
    }
}
