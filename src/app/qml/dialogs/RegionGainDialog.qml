import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import ThomisGaragenBand

// Sets the gain of all selected regions.
Dialog {
    id: root
    required property AppController app

    parent: Overlay.overlay
    anchors.centerIn: parent
    modal: true
    width: 380
    title: app.selection.regionCount > 1 ? qsTr("Gain of %1 Regions").arg(app.selection.regionCount)
                                         : qsTr("Region Gain")

    onAboutToShow: slider.value = app.edit.selectedRegionGainDb()
    onAccepted: app.edit.setSelectedRegionsGain(slider.value)

    footer: DialogButtonBox {
        Button {
            text: qsTr("Cancel")
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }
        Button {
            text: qsTr("OK")
            highlighted: true
            DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 12

        Slider {
            id: slider
            Layout.fillWidth: true
            from: -40
            to: 12
            stepSize: 0.5
            focusPolicy: Qt.NoFocus
        }
        Label {
            Layout.preferredWidth: 70
            horizontalAlignment: Text.AlignRight
            text: root.app.formatDb(slider.value)
        }
        Button {
            text: qsTr("0 dB")
            focusPolicy: Qt.NoFocus
            onClicked: slider.value = 0
        }
    }
}
