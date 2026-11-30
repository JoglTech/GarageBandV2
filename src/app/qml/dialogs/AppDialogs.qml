import QtQuick
import QtQuick.Dialogs
import ThomisGaragenBand

// All file dialogs plus the "unsaved changes" confirmation.
Item {
    id: root
    required property AppController app

    // Action to run once the user has saved or discarded unsaved changes.
    property var pendingAction: null
    property bool quitConfirmed: false

    signal quitRequested()

    function runAfterSaveCheck(action) {
        if (!root.app.project.modified) {
            action()
            return
        }
        root.pendingAction = action
        unsavedDialog.open()
    }

    function newSong() { runAfterSaveCheck(() => root.app.document.newProject()) }
    function openSong() { runAfterSaveCheck(() => openDialog.open()) }
    function save() {
        if (!root.app.document.save())
            saveDialog.open()
    }
    function saveAs() { saveDialog.open() }
    function importAudio() { importDialog.open() }
    function exportSong() { exportOptions.open() }
    function quit() {
        runAfterSaveCheck(() => {
            root.quitConfirmed = true
            root.quitRequested()
        })
    }

    function finishPending() {
        const action = root.pendingAction
        root.pendingAction = null
        if (action)
            action()
    }

    MessageDialog {
        id: unsavedDialog
        title: qsTr("Unsaved Changes")
        text: qsTr("Do you want to save the changes to \"%1\"?").arg(root.app.project.title)
        informativeText: qsTr("Your changes will be lost if you don't save them.")
        buttons: MessageDialog.Save | MessageDialog.Discard | MessageDialog.Cancel
        onButtonClicked: (button, role) => {
            if (button === MessageDialog.Save) {
                if (root.app.document.save()) {
                    if (!root.app.project.modified)
                        root.finishPending()
                    else
                        root.pendingAction = null // saving failed; error already shown
                } else {
                    // No file yet: ask for one, continue afterwards.
                    saveDialog.continueAfterSave = true
                    saveDialog.open()
                }
            } else if (button === MessageDialog.Discard) {
                root.finishPending()
            } else {
                root.pendingAction = null
            }
        }
    }

    FileDialog {
        id: openDialog
        title: qsTr("Open Song")
        fileMode: FileDialog.OpenFile
        nameFilters: root.app.document.projectNameFilters
        currentFolder: root.app.document.documentsFolder
        onAccepted: root.app.document.open(selectedFile)
    }

    FileDialog {
        id: saveDialog
        property bool continueAfterSave: false
        title: qsTr("Save Song")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "gbproj"
        nameFilters: root.app.document.projectNameFilters
        currentFolder: root.app.document.documentsFolder
        selectedFile: root.app.document.documentsFolder + "/" + root.app.document.suggestedFileName + ".gbproj"
        onAccepted: {
            const ok = root.app.document.saveAs(selectedFile)
            if (continueAfterSave) {
                continueAfterSave = false
                if (ok)
                    root.finishPending()
                else
                    root.pendingAction = null
            }
        }
        onRejected: {
            if (continueAfterSave) {
                continueAfterSave = false
                root.pendingAction = null
            }
        }
    }

    FileDialog {
        id: importDialog
        title: qsTr("Import Audio File")
        fileMode: FileDialog.OpenFiles
        nameFilters: root.app.document.audioNameFilters
        currentFolder: root.app.document.documentsFolder
        onAccepted: root.app.document.importFiles(selectedFiles, -1, -1)
    }

    ExportDialog {
        id: exportOptions
        app: root.app
        onFileRequested: {
            const document = root.app.document
            exportDialog.nameFilters = document.exportNameFilters()
            exportDialog.defaultSuffix = document.exportExtension()
            exportDialog.selectedFile = document.documentsFolder + "/" + document.suggestedFileName + "."
                                        + document.exportExtension()
            exportDialog.open()
        }
    }

    FileDialog {
        id: exportDialog
        title: qsTr("Export Song to Disk")
        fileMode: FileDialog.SaveFile
        currentFolder: root.app.document.documentsFolder
        onAccepted: root.app.document.exportSong(selectedFile)
    }
}
