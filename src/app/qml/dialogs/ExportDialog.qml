import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import ThomisGaragenBand

// "Export Song to Disk": choose format and quality, then pick the file.
Dialog {
    id: root
    required property AppController app
    readonly property DocumentController document: app.document

    signal fileRequested()

    parent: Overlay.overlay
    anchors.centerIn: parent
    modal: true
    title: qsTr("Export Song to Disk")
    width: 440

    readonly property var currentFormat: {
        const formats = document.exportFormats
        for (let i = 0; i < formats.length; ++i) {
            if (formats[i].id === document.exportFormatId)
                return formats[i]
        }
        return formats[0]
    }

    onAboutToShow: rangeLabel.text = document.exportRangeDescription()

    footer: DialogButtonBox {
        Button {
            text: qsTr("Cancel")
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }
        Button {
            text: qsTr("Export…")
            highlighted: true
            DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
        }
    }

    onAccepted: fileRequested()

    GridLayout {
        anchors.fill: parent
        columns: 2
        columnSpacing: 12
        rowSpacing: 12

        Label { text: qsTr("Format:"); Layout.alignment: Qt.AlignRight }
        ComboBox {
            id: formatBox
            Layout.fillWidth: true
            focusPolicy: Qt.NoFocus
            model: root.document.exportFormats
            textRole: "name"
            currentIndex: {
                const formats = root.document.exportFormats
                for (let i = 0; i < formats.length; ++i) {
                    if (formats[i].id === root.document.exportFormatId)
                        return i
                }
                return 0
            }
            delegate: ItemDelegate {
                required property var modelData
                required property int index
                width: formatBox.width
                enabled: modelData.available
                text: modelData.available ? modelData.name : qsTr("%1 (not available)").arg(modelData.name)
                highlighted: formatBox.highlightedIndex === index
            }
            onActivated: (index) => root.document.exportFormatId = root.document.exportFormats[index].id
        }

        Label { text: root.currentFormat.lossless ? qsTr("Bit Depth:") : qsTr("Quality:"); Layout.alignment: Qt.AlignRight }
        ComboBox {
            Layout.fillWidth: true
            focusPolicy: Qt.NoFocus
            model: root.currentFormat.qualities
            currentIndex: root.document.exportQuality
            onActivated: (index) => root.document.exportQuality = index
        }

        Item { width: 1; height: 1 }
        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            color: Theme.textDim
            font.pixelSize: 12
            text: root.currentFormat.lossless
                  ? qsTr("Lossless — identical to the mix.")
                  : qsTr("Compressed — smaller files; higher bit rates sound better.")
        }

        Label { text: qsTr("Range:"); Layout.alignment: Qt.AlignRight }
        Label {
            id: rangeLabel
            Layout.fillWidth: true
            wrapMode: Text.Wrap
        }
    }
}
