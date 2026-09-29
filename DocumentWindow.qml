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
        anchors.fill: parent
    }
}
