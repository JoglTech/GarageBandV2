import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import ThomisGaragenBand

ApplicationWindow {
    id: window

    required property AppController app

    property bool libraryVisible: true
    property bool smartControlsVisible: true

    // Single-key shortcuts must not fire while the user is typing.
    readonly property bool editingText: activeFocusItem !== null && activeFocusItem instanceof TextInput

    width: 1480
    height: 920
    minimumWidth: 1100
    minimumHeight: 640
    visible: true
    title: app.document.windowTitle
    color: Theme.window

    // Dark palette for all Qt Quick Controls (menus, text fields, combo boxes, dialogs).
    // Set here explicitly because not every Qt version/platform picks up the
    // application palette for Qt Quick Controls.
    palette.window: Theme.panel
    palette.windowText: Theme.text
    palette.base: "#1f1f1f"
    palette.alternateBase: Theme.panel
    palette.text: Theme.text
    palette.button: "#3c3c3e"
    palette.buttonText: Theme.text
    palette.brightText: "#ffffff"
    palette.highlight: Theme.accent
    palette.highlightedText: "#ffffff"
    palette.toolTipBase: "#3a3a3a"
    palette.toolTipText: Theme.text
    palette.placeholderText: Theme.textDim
    palette.light: "#505050"
    palette.midlight: "#444444"
    palette.mid: "#303030"
    palette.dark: "#181818"
    palette.shadow: "#000000"
    palette.disabled.text: Theme.textDim
    palette.disabled.windowText: Theme.textDim
    palette.disabled.buttonText: Theme.textDim

    onClosing: (close) => {
        if (!dialogs.quitConfirmed && app.project.modified) {
            close.accepted = false
            dialogs.quit()
        }
    }

    // ------------------------------------------------------------------ actions
    Action { id: newAction; text: qsTr("New"); shortcut: StandardKey.New; onTriggered: dialogs.newSong() }
    Action { id: openAction; text: qsTr("Open…"); shortcut: StandardKey.Open; onTriggered: dialogs.openSong() }
    Action { id: saveAction; text: qsTr("Save"); shortcut: StandardKey.Save; onTriggered: dialogs.save() }
    Action { id: saveAsAction; text: qsTr("Save As…"); shortcut: "Ctrl+Shift+S"; onTriggered: dialogs.saveAs() }
    Action { id: importAction; text: qsTr("Import Audio File…"); shortcut: "Ctrl+Shift+I"; onTriggered: dialogs.importAudio() }
    Action {
        id: exportAction
        text: qsTr("Export Song to Disk…")
        shortcut: "Ctrl+E"
        enabled: !app.document.exporting
        onTriggered: dialogs.exportSong()
    }
    Action { id: quitAction; text: qsTr("Quit"); shortcut: StandardKey.Quit; onTriggered: window.close() }

    Action {
        id: undoAction
        text: app.edit.undoText.length > 0 ? qsTr("Undo %1").arg(app.edit.undoText) : qsTr("Undo")
        shortcut: StandardKey.Undo
        enabled: app.edit.canUndo && !window.editingText
        onTriggered: app.edit.undo()
    }
    Action {
        id: redoAction
        text: app.edit.redoText.length > 0 ? qsTr("Redo %1").arg(app.edit.redoText) : qsTr("Redo")
        shortcut: StandardKey.Redo
        enabled: app.edit.canRedo && !window.editingText
        onTriggered: app.edit.redo()
    }
    Action { id: cutAction; text: qsTr("Cut"); shortcut: StandardKey.Cut; enabled: app.selection.hasRegion && !window.editingText; onTriggered: app.edit.cutSelectedRegion() }
    Action { id: copyAction; text: qsTr("Copy"); shortcut: StandardKey.Copy; enabled: app.selection.hasRegion && !window.editingText; onTriggered: app.edit.copySelectedRegion() }
    Action { id: pasteAction; text: qsTr("Paste"); shortcut: StandardKey.Paste; enabled: app.edit.canPaste && !window.editingText; onTriggered: app.edit.paste() }
    Action { id: duplicateAction; text: qsTr("Duplicate"); shortcut: "Ctrl+D"; enabled: app.selection.hasRegion; onTriggered: app.edit.duplicateSelectedRegion() }
    Action { id: splitAction; text: qsTr("Split Region at Playhead"); shortcut: "Ctrl+T"; onTriggered: app.edit.splitAtPlayhead() }
    Action { id: deleteRegionAction; text: qsTr("Delete Region"); enabled: app.selection.hasRegion; onTriggered: app.edit.deleteSelectedRegion() }
    Action { id: selectAllAction; text: qsTr("Select All Regions"); shortcut: StandardKey.SelectAll; enabled: !window.editingText; onTriggered: app.selection.selectAllRegions() }
    Action { id: regionGainAction; text: qsTr("Region Gain\u2026"); enabled: app.selection.hasRegion; onTriggered: regionGainDialog.open() }
    Action { id: removeFadesAction; text: qsTr("Remove Fades"); enabled: app.selection.hasRegion; onTriggered: app.edit.removeSelectedFades() }

    Action { id: newTrackAction; text: qsTr("New Audio Track"); shortcut: "Ctrl+Alt+N"; onTriggered: app.edit.addTrack() }
    Action { id: moveTrackUpAction; text: qsTr("Move Track Up"); shortcut: "Ctrl+Alt+Up"; enabled: app.selection.trackIndex > 0; onTriggered: app.edit.moveSelectedTrackUp() }
    Action { id: moveTrackDownAction; text: qsTr("Move Track Down"); shortcut: "Ctrl+Alt+Down"; enabled: app.selection.trackIndex >= 0 && app.selection.trackIndex < app.project.tracks.count - 1; onTriggered: app.edit.moveSelectedTrackDown() }
    Action { id: deleteTrackAction; text: qsTr("Delete Track"); shortcut: "Ctrl+Backspace"; enabled: app.selection.track !== null; onTriggered: app.edit.deleteSelectedTrack() }
    Action {
        id: muteAction
        text: qsTr("Mute Track")
        shortcut: "M"
        enabled: app.selection.track !== null && !window.editingText
        onTriggered: app.selection.track.muted = !app.selection.track.muted
    }
    Action {
        id: soloAction
        text: qsTr("Solo Track")
        shortcut: "S"
        enabled: app.selection.track !== null && !window.editingText
        onTriggered: app.selection.track.solo = !app.selection.track.solo
    }

    Action { id: playAction; text: app.transport.playing ? qsTr("Stop") : qsTr("Play"); shortcut: "Space"; enabled: !window.editingText; onTriggered: app.transport.togglePlay() }
    Action { id: recordAction; text: qsTr("Record"); shortcut: "R"; enabled: !window.editingText; onTriggered: app.transport.toggleRecord() }
    Action { id: startAction; text: qsTr("Go to Beginning"); shortcut: "Return"; enabled: !window.editingText; onTriggered: app.transport.goToStart() }
    Action { id: rewindAction; text: qsTr("Rewind"); shortcut: ","; enabled: !window.editingText; onTriggered: app.transport.rewind() }
    Action { id: forwardAction; text: qsTr("Forward"); shortcut: "."; enabled: !window.editingText; onTriggered: app.transport.fastForward() }
    Action { id: cycleAction; text: qsTr("Cycle"); shortcut: "C"; checkable: true; checked: app.project.cycleEnabled; enabled: !window.editingText; onTriggered: app.transport.toggleCycle() }
    Action { id: metronomeAction; text: qsTr("Metronome"); shortcut: "K"; checkable: true; checked: app.project.metronomeEnabled; enabled: !window.editingText; onTriggered: app.transport.toggleMetronome() }
    Action { id: countInAction; text: qsTr("Count-in"); checkable: true; checked: app.project.countInEnabled; onTriggered: app.transport.toggleCountIn() }
    Action { id: snapAction; text: qsTr("Snap to Grid"); shortcut: "G"; checkable: true; checked: app.timeline.snapEnabled; enabled: !window.editingText; onTriggered: app.timeline.snapEnabled = !app.timeline.snapEnabled }

    Action { id: libraryAction; text: qsTr("Show Library"); shortcut: "Y"; checkable: true; checked: window.libraryVisible; enabled: !window.editingText; onTriggered: window.libraryVisible = !window.libraryVisible }
    Action { id: smartAction; text: qsTr("Show Smart Controls"); shortcut: "B"; checkable: true; checked: window.smartControlsVisible; enabled: !window.editingText; onTriggered: window.smartControlsVisible = !window.smartControlsVisible }
    Action { id: zoomInAction; text: qsTr("Zoom In"); shortcut: StandardKey.ZoomIn; onTriggered: app.timeline.zoomIn() }
    Action { id: zoomOutAction; text: qsTr("Zoom Out"); shortcut: StandardKey.ZoomOut; onTriggered: app.timeline.zoomOut() }

    // Delete / Backspace both remove the selected region.
    Shortcut {
        sequences: [StandardKey.Delete, "Backspace"]
        enabled: app.selection.hasRegion && !window.editingText
        onActivated: app.edit.deleteSelectedRegion()
    }
    Shortcut {
        sequence: "Home"
        enabled: !window.editingText
        onActivated: app.transport.goToStart()
    }

    // ------------------------------------------------------------------ menus
    menuBar: MenuBar {
        Menu {
            title: qsTr("&File")
            MenuItem { action: newAction }
            MenuItem { action: openAction }
            MenuSeparator {}
            MenuItem { action: saveAction }
            MenuItem { action: saveAsAction }
            MenuSeparator {}
            MenuItem { action: importAction }
            MenuItem { action: exportAction }
            MenuSeparator {}
            MenuItem { action: quitAction }
        }
        Menu {
            title: qsTr("&Edit")
            MenuItem { action: undoAction }
            MenuItem { action: redoAction }
            MenuSeparator {}
            MenuItem { action: cutAction }
            MenuItem { action: copyAction }
            MenuItem { action: pasteAction }
            MenuItem { action: duplicateAction }
            MenuItem { action: deleteRegionAction }
            MenuItem { action: selectAllAction }
            MenuSeparator {}
            MenuItem { action: splitAction }
            MenuItem { action: regionGainAction }
            MenuItem { action: removeFadesAction }
        }
        Menu {
            title: qsTr("&Track")
            MenuItem { action: newTrackAction }
            MenuItem { action: deleteTrackAction }
            MenuSeparator {}
            MenuItem { action: moveTrackUpAction }
            MenuItem { action: moveTrackDownAction }
            MenuSeparator {}
            MenuItem { action: muteAction }
            MenuItem { action: soloAction }
        }
        Menu {
            title: qsTr("&Record")
            MenuItem { action: recordAction }
            MenuSeparator {}
            MenuItem { action: countInAction }
            MenuItem { action: metronomeAction }
        }
        Menu {
            title: qsTr("&Control")
            MenuItem { action: playAction }
            MenuItem { action: startAction }
            MenuItem { action: rewindAction }
            MenuItem { action: forwardAction }
            MenuSeparator {}
            MenuItem { action: cycleAction }
            MenuItem { action: snapAction }
        }
        Menu {
            title: qsTr("&View")
            MenuItem { action: libraryAction }
            MenuItem { action: smartAction }
            MenuSeparator {}
            MenuItem { action: zoomInAction }
            MenuItem { action: zoomOutAction }
        }
    }

    header: ControlBar {
        app: window.app
        libraryVisible: window.libraryVisible
        smartControlsVisible: window.smartControlsVisible
        onToggleLibrary: window.libraryVisible = !window.libraryVisible
        onToggleSmartControls: window.smartControlsVisible = !window.smartControlsVisible
    }

    // ------------------------------------------------------------------ layout
    RowLayout {
        anchors.fill: parent
        spacing: 0

        LibraryPanel {
            app: window.app
            visible: window.libraryVisible
            Layout.preferredWidth: 250
            Layout.fillHeight: true
        }

        ColumnLayout {
            spacing: 0
            Layout.fillWidth: true
            Layout.fillHeight: true

            TracksArea {
                app: window.app
                Layout.fillWidth: true
                Layout.fillHeight: true
            }

            SmartControls {
                app: window.app
                visible: window.smartControlsVisible
                Layout.fillWidth: true
                Layout.preferredHeight: 320
            }
        }
    }

    StatusToast {
        app: window.app
    }

    RegionGainDialog {
        id: regionGainDialog
        app: window.app
    }

    AppDialogs {
        id: dialogs
        app: window.app
        onQuitRequested: window.close()
    }
}
