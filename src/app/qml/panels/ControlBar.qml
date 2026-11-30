import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import ThomisGaragenBand

// Top control bar: view toggles, transport, LCD, count-in / metronome, master volume.
Rectangle {
    id: root
    required property AppController app
    property bool libraryVisible: true
    property bool smartControlsVisible: true
    signal toggleLibrary()
    signal toggleSmartControls()

    readonly property TransportController transport: app.transport

    implicitHeight: 58
    gradient: Gradient {
        GradientStop { position: 0.0; color: "#47474a" }
        GradientStop { position: 1.0; color: Theme.toolbar }
    }

    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: Theme.toolbarBorder
    }

    // Left: view toggles
    Row {
        anchors.left: parent.left
        anchors.leftMargin: 14
        anchors.verticalCenter: parent.verticalCenter
        spacing: 8

        IconButton {
            iconName: "library"
            iconSize: 18
            checked: root.libraryVisible
            activeColor: Theme.text
            activeBackground: "#5c5c60"
            toolTipText: qsTr("Library (Y)")
            onClicked: root.toggleLibrary()
        }
        IconButton {
            iconName: "smartcontrols"
            iconSize: 18
            checked: root.smartControlsVisible
            activeColor: Theme.text
            activeBackground: "#5c5c60"
            toolTipText: qsTr("Smart Controls (B)")
            onClicked: root.toggleSmartControls()
        }
    }

    // Centre: transport + LCD
    Row {
        anchors.centerIn: parent
        spacing: 10

        Row {
            anchors.verticalCenter: parent.verticalCenter
            spacing: 4
            IconButton {
                flat: true
                iconName: "rewind"
                iconSize: 18
                toolTipText: qsTr("Rewind (,)")
                onClicked: root.transport.rewind()
            }
            IconButton {
                flat: true
                iconName: "forward"
                iconSize: 18
                toolTipText: qsTr("Forward (.)")
                onClicked: root.transport.fastForward()
            }
            IconButton {
                flat: true
                iconName: "tostart"
                iconSize: 16
                toolTipText: qsTr("Go to Beginning (Return)")
                onClicked: root.transport.goToStart()
            }
            IconButton {
                flat: true
                iconName: root.transport.playing ? "stop" : "play"
                iconSize: 18
                checked: root.transport.playing
                activeColor: Theme.accentLight
                toolTipText: root.transport.playing ? qsTr("Stop (Space)") : qsTr("Play (Space)")
                onClicked: root.transport.togglePlay()
            }
            IconButton {
                flat: true
                iconName: "record"
                iconSize: 16
                iconColor: Theme.record
                activeColor: "#ff6b63"
                checked: root.transport.recording
                activeBackground: "#5a2523"
                toolTipText: qsTr("Record (R)")
                onClicked: root.transport.toggleRecord()
            }
            IconButton {
                flat: true
                iconName: "cycle"
                iconSize: 18
                    checked: root.app.project.cycleEnabled
                activeColor: Theme.cycle
                toolTipText: qsTr("Cycle (C)")
                onClicked: root.transport.toggleCycle()
            }
        }

        LcdDisplay {
            app: root.app
            anchors.verticalCenter: parent.verticalCenter
        }

        Row {
            anchors.verticalCenter: parent.verticalCenter
            spacing: 4
            IconButton {
                flat: true
                label: "1234"
                    checked: root.app.project.countInEnabled
                activeColor: Theme.accentLight
                toolTipText: qsTr("Count-in")
                onClicked: root.transport.toggleCountIn()
            }
            IconButton {
                flat: true
                iconName: "metronome"
                iconSize: 18
                    checked: root.app.project.metronomeEnabled
                activeColor: Theme.accentLight
                toolTipText: qsTr("Metronome (K)")
                onClicked: root.transport.toggleMetronome()
            }
        }
    }

    // Right: master volume
    Row {
        anchors.right: parent.right
        anchors.rightMargin: 18
        anchors.verticalCenter: parent.verticalCenter
        spacing: 8

        DarkSlider {
            width: 170
            anchors.verticalCenter: parent.verticalCenter
            showMeter: true
            meterLeft: root.app.project.master.meterLeft
            meterRight: root.app.project.master.meterRight
            value: root.app.project.master.volume
            toolTipText: qsTr("Master Volume: %1").arg(root.app.formatDb(root.app.project.master.volumeDb))
            onMoved: root.app.project.master.volume = value
            onResetRequested: root.app.project.master.resetVolume()
        }
    }
}
