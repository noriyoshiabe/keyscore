import QtQuick
import QtQuick.Window

Window {
    id: rootWindow
    width: 800
    height: 600
    visible: false
    title: "Keyscore"

    Shortcut {
        sequences: Qt.platform.os === "osx" ? ["Ctrl+W"] : ["Ctrl+W", "Alt+F4"]
        onActivated: rootWindow.close()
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
}
