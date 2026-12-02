import QtQuick
import QtQuick.Dialogs
import QtQuick.Window

Window {
    id: rootWindow
    required property QtObject documentManager

    width: 800
    height: 600
    visible: false
    title: mainCanvas.documentName + (mainCanvas.modified ? "*" : "")

    // The keys are in the keyMap of the core, which sends these actions here.
    // See docs/decisions/0038-file-commands.md.
    Connections {
        target: mainCanvas
        function onNewDocumentRequested() {
            rootWindow.documentManager.newDocument()
        }
        function onOpenRequested() {
            openDialog.open()
        }
        function onSaveRequested() {
            rootWindow.save()
        }
        function onSaveAsRequested() {
            saveDialog.open()
        }
        function onCloseRequested() {
            rootWindow.close()
        }
    }

    function save() {
        if (mainCanvas.filePath === "") {
            saveDialog.open()
            return
        }
        showSaveError(mainCanvas.save())
    }

    function showSaveError(error) {
        if (error !== "") {
            showError(qsTr("The document could not be saved."), error)
        }
    }

    function showError(text, detail) {
        errorDialog.text = text
        errorDialog.informativeText = detail
        errorDialog.open()
    }

    MainCanvas {
        id: mainCanvas
        objectName: "mainCanvas"
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: statusBar.top
    }

    Rectangle {
        id: statusBar
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: statusText.implicitHeight + 8
        color: "#f0f0f0"

        Text {
            id: statusText
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: 8
            text: mainCanvas.status
        }
    }

    FileDialog {
        id: openDialog
        objectName: "openDialog"
        fileMode: FileDialog.OpenFile
        nameFilters: [qsTr("MNX files (*.json)"), qsTr("All files (*)")]
        onAccepted: {
            const error = rootWindow.documentManager.open(selectedFile, rootWindow)
            if (error !== "") {
                rootWindow.showError(qsTr("The file could not be opened."), error)
            }
        }
    }

    FileDialog {
        id: saveDialog
        objectName: "saveDialog"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "json"
        nameFilters: [qsTr("MNX files (*.json)")]
        onAccepted: rootWindow.showSaveError(mainCanvas.saveAs(selectedFile))
    }

    MessageDialog {
        id: errorDialog
        objectName: "errorDialog"
        buttons: MessageDialog.Ok
    }
}
