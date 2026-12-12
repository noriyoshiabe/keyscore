import QtQuick
// The first style that is imported becomes the style of the app, so the style of the platform comes before Basic.
import QtQuick.Controls
import QtQuick.Controls.Basic as Basic
import QtQuick.Dialogs
import QtQuick.Window

Window {
    id: rootWindow
    required property DocumentManager documentManager
    // A scripted run writes the messages to the log, so that they do not take the keys.
    property bool logsMessages: false

    width: 800
    height: 600
    visible: false
    title: mainCanvas.documentName + (mainCanvas.modified ? "*" : "")

    // Set once the changes are saved or given up, so the next close goes through.
    property bool closeConfirmed: false
    // Set while the save dialog asks for a file to save to before closing.
    property bool closesAfterSave: false

    onClosing: close => {
        if (mainCanvas.modified && !closeConfirmed) {
            close.accepted = false
            closeDialog.open()
        }
    }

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
            return false
        }
        return showSaveError(mainCanvas.save())
    }

    // Returns whether it was saved.
    function showSaveError(error) {
        if (error !== "") {
            showMessage(qsTr("The document could not be saved."), error, "")
        }
        return error === ""
    }

    // The file that the save dialog gives.
    function saveAs(url) {
        const saved = showSaveError(mainCanvas.saveAs(url))
        if (closesAfterSave) {
            if (saved) {
                closeWithoutSaving()
            }
            else {
                cancelClose()
            }
        }
        closesAfterSave = false
    }

    // An untitled document closes after the save dialog, unless the dialog is canceled.
    function saveAndClose() {
        closesAfterSave = mainCanvas.filePath === ""
        if (save()) {
            closeWithoutSaving()
        }
        else if (!closesAfterSave) {
            cancelClose()
        }
    }

    // The window stays, and so a quit that asked it stops.
    function cancelClose() {
        closesAfterSave = false
        documentManager.cancelQuit()
    }

    function closeWithoutSaving() {
        closeConfirmed = true
        close()
    }

    // A dialog of Qt Quick, as on Linux and the offscreen platform, keeps the focus when it closes.
    // The keys go to the canvas again.
    function restoreFocus(dialogVisible) {
        if (!dialogVisible) {
            mainCanvas.forceActiveFocus()
        }
    }

    // DocumentManager shows the errors and the warnings of the files that it opens here too.
    // A message with details goes to MessageWindow, and one without to the native MessageDialog.
    function showMessage(text, informativeText, detailedText) {
        if (logsMessages) {
            console.warn([text, informativeText, detailedText].filter(line => line !== "").join("\n"))
            return
        }
        if (detailedText === "") {
            messageDialog.text = text
            messageDialog.informativeText = informativeText
            messageDialog.open()
            return
        }
        messageWindow.text = text
        messageWindow.informativeText = informativeText
        messageWindow.detailedText = detailedText
        messageWindow.open()
    }

    MainCanvas {
        id: mainCanvas
        objectName: "mainCanvas"
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: statusBar.top
    }

    // The core keeps the scroll, and moves it too, so the bar and the canvas set each other.
    // The canvas ignores a position that does not move it, which ends the round.
    // The bar of the Basic style lies over the pages and shows only while it is used, as the scroll bars of macOS do by default.
    // The bar of the macOS style would always show, and hide the gray right of the pages.
    Basic.ScrollBar {
        id: scrollBar
        objectName: "scrollBar"
        anchors.top: mainCanvas.top
        anchors.right: mainCanvas.right
        anchors.bottom: mainCanvas.bottom
        orientation: Qt.Vertical
        policy: mainCanvas.viewportHeight < mainCanvas.contentHeight ? Basic.ScrollBar.AsNeeded : Basic.ScrollBar.AlwaysOff
        active: hovered || pressed || hideTimer.running
        size: mainCanvas.contentHeight > 0 ? mainCanvas.viewportHeight / mainCanvas.contentHeight : 1
        // The keys stay with the canvas.
        focusPolicy: Qt.NoFocus
        onPositionChanged: mainCanvas.scrollTop = position * mainCanvas.contentHeight
    }

    // Shows the bar for a while after each scroll.
    Timer {
        id: hideTimer
        interval: 1000
    }

    Connections {
        target: mainCanvas
        function onScrollChanged() {
            if (mainCanvas.contentHeight > 0) {
                scrollBar.position = mainCanvas.scrollTop / mainCanvas.contentHeight
            }
            hideTimer.restart()
        }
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
        onVisibleChanged: rootWindow.restoreFocus(visible)
        fileMode: FileDialog.OpenFile
        nameFilters: [qsTr("MNX files (*.json)"), qsTr("All files (*)")]
        onAccepted: {
            const error = rootWindow.documentManager.open(selectedFile, rootWindow)
            if (error !== "") {
                rootWindow.showMessage(qsTr("The file could not be opened."), error, "")
            }
        }
    }

    FileDialog {
        id: saveDialog
        objectName: "saveDialog"
        onVisibleChanged: rootWindow.restoreFocus(visible)
        fileMode: FileDialog.SaveFile
        defaultSuffix: "json"
        nameFilters: [qsTr("MNX files (*.json)")]
        onAccepted: rootWindow.saveAs(selectedFile)
        onRejected: {
            if (rootWindow.closesAfterSave) {
                rootWindow.cancelClose()
            }
        }
    }

    MessageDialog {
        id: closeDialog
        objectName: "closeDialog"
        onVisibleChanged: rootWindow.restoreFocus(visible)
        text: qsTr("Do you want to save the changes to %1?").arg(mainCanvas.documentName)
        informativeText: qsTr("The changes are lost if you do not save them.")
        buttons: MessageDialog.Save | MessageDialog.Discard | MessageDialog.Cancel
        // Qt shows a window modal message dialog of its own on macOS 26 and later, so it is application modal to be native.
        modality: Qt.ApplicationModal
        onButtonClicked: (button, role) => {
            if (button === MessageDialog.Save) {
                // The save dialog of an untitled document opens after this dialog has closed.
                Qt.callLater(rootWindow.saveAndClose)
            }
            else if (button === MessageDialog.Discard) {
                rootWindow.closeWithoutSaving()
            }
            else {
                rootWindow.cancelClose()
            }
        }
    }

    MessageWindow {
        id: messageWindow
        objectName: "messageWindow"
        transientParent: rootWindow
        onVisibleChanged: rootWindow.restoreFocus(visible)
    }

    MessageDialog {
        id: messageDialog
        objectName: "messageDialog"
        onVisibleChanged: rootWindow.restoreFocus(visible)
        buttons: MessageDialog.Ok
        modality: Qt.ApplicationModal
    }
}
