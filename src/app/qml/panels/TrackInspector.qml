import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import ThomisGaragenBand

// Left part of the Smart Controls: recording settings and plug-in switches
// (or output information in master mode).
Rectangle {
    id: root
    required property AppController app
    property Track track
    property bool masterMode: false

    color: Theme.panel

    component SectionTitle: Text {
        color: Theme.text
        font.pixelSize: 13
        font.bold: true
        Layout.topMargin: 6
    }
    component FieldLabel: Text {
        color: Theme.textDim
        font.pixelSize: 12
        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
    }
    component PluginRow: RowLayout {
        id: pluginRow
        property string title
        property bool on: false
        signal toggled()
        Layout.fillWidth: true
        IconButton {
            implicitWidth: 24
            implicitHeight: 20
            iconName: "power"
            iconSize: 12
            checked: pluginRow.on
            activeBackground: Theme.accent
            activeColor: "#ffffff"
            onClicked: pluginRow.toggled()
        }
        Text {
            text: pluginRow.title
            color: pluginRow.on ? Theme.text : Theme.textDim
            font.pixelSize: 13
            Layout.fillWidth: true
        }
    }

    // ---------------------------------------------------------------- track
    Flickable {
        anchors.fill: parent
        anchors.margins: 14
        visible: !root.masterMode && root.track !== null
        contentHeight: trackColumn.implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}

        ColumnLayout {
            id: trackColumn
            width: parent.width
            spacing: 8

            SectionTitle { text: qsTr("Recording Settings") }

            GridLayout {
                columns: 2
                columnSpacing: 10
                rowSpacing: 8
                Layout.fillWidth: true

                FieldLabel { text: qsTr("Record Level:") }
                DarkSlider {
                    Layout.fillWidth: true
                    value: root.track ? root.track.recordLevel : 0
                    toolTipText: root.track ? root.app.formatDb(root.track.recordLevelDb) : ""
                    onMoved: root.track.recordLevel = value
                    onResetRequested: root.track.resetRecordLevel()
                }

                FieldLabel { text: qsTr("Input:") }
                ComboBox {
                    id: inputBox
                    Layout.fillWidth: true
                    focusPolicy: Qt.NoFocus
                    model: root.app.inputDevices
                    textRole: "label"
                    enabled: !root.app.transport.recording && root.app.inputDevices.count > 0
                    displayText: root.app.inputDevices.count > 0 ? currentText : qsTr("No input device")
                    currentIndex: root.track ? root.app.inputDevices.indexOf(root.track.inputDeviceId, root.track.inputChannel) : -1
                    onActivated: (index) => {
                        root.track.inputDeviceId = root.app.inputDevices.deviceIdAt(index)
                        root.track.inputChannel = root.app.inputDevices.channelAt(index)
                    }
                }

                FieldLabel { text: qsTr("Monitoring:") }
                IconButton {
                    implicitWidth: 30
                    implicitHeight: 22
                    iconName: "monitor"
                    iconSize: 14
                    checked: root.track ? root.track.monitoring : false
                    activeBackground: "#e08a2e"
                    activeColor: "#ffffff"
                    toolTipText: qsTr("Hear the input while playing or recording (use headphones)")
                    onClicked: root.track.monitoring = !root.track.monitoring
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                CheckBox {
                    text: qsTr("Noise Gate")
                    focusPolicy: Qt.NoFocus
                    checked: root.track ? root.track.gateEnabled : false
                    onToggled: root.track.gateEnabled = checked
                }
                DarkSlider {
                    Layout.fillWidth: true
                    enabled: root.track ? root.track.gateEnabled : false
                    from: -80
                    to: -20
                    value: root.track ? root.track.gateThresholdDb : -60
                    toolTipText: qsTr("Threshold: %1 dB").arg(Math.round(value))
                    onMoved: root.track.gateThresholdDb = value
                }
            }

            Rectangle { Layout.fillWidth: true; height: 1; color: Theme.panelBorder; Layout.topMargin: 4 }

            SectionTitle { text: qsTr("Plug-ins") }

            PluginRow {
                title: qsTr("Noise Gate")
                on: root.track ? root.track.gateEnabled : false
                onToggled: root.track.gateEnabled = !root.track.gateEnabled
            }
            PluginRow {
                title: qsTr("Channel EQ")
                on: root.track ? root.track.eqEnabled : false
                onToggled: root.track.eqEnabled = !root.track.eqEnabled
            }
            PluginRow {
                title: qsTr("Compressor")
                on: root.track ? root.track.compressorEnabled : false
                onToggled: root.track.compressorEnabled = !root.track.compressorEnabled
            }
        }
    }

    // ---------------------------------------------------------------- master
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        visible: root.masterMode
        spacing: 10

        SectionTitle { text: qsTr("Output") }
        Text {
            text: root.app.engine.outputAvailable ? root.app.engine.outputDeviceName : qsTr("No output device")
            color: Theme.text
            font.pixelSize: 13
            elide: Text.ElideRight
            Layout.fillWidth: true
        }
        Text {
            text: qsTr("%1 Hz").arg(root.app.project.sampleRate)
            color: Theme.textDim
            font.pixelSize: 12
        }
        LevelMeter {
            Layout.fillWidth: true
            Layout.preferredHeight: 10
            levelLeft: root.app.project.master.meterLeft
            levelRight: root.app.project.master.meterRight
        }
        Item { Layout.fillHeight: true }
    }
}
