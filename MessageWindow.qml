import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// A message with a list that can be long, such as the warnings of the files that open.
// MessageDialog shows its details only in a dialog drawn by Qt on macOS, so this window takes the style of the platform instead.
Window {
    id: messageWindow

    property alias text: textLabel.text
    property alias informativeText: informativeLabel.text
    property alias detailedText: detailsArea.text

    // The height fits the message, up to the most that the screen can show well.
    // The details scroll past that.
    width: 560
    height: Math.min(content.implicitHeight + 2 * content.anchors.margins, Screen.desktopAvailableHeight * 0.7)
    minimumWidth: 360
    minimumHeight: 260
    title: Qt.application.name
    flags: Qt.Dialog
    modality: Qt.ApplicationModal
    color: palette.window

    ColumnLayout {
        id: content
        anchors.fill: parent
        anchors.margins: 20
        spacing: 12

        Label {
            id: textLabel
            Layout.fillWidth: true
            font.bold: true
            wrapMode: Text.Wrap
        }

        Label {
            id: informativeLabel
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            visible: text !== ""
        }

        // The frame is a Rectangle around the ScrollView, because the macOS style does not let a TextArea take another background.
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            implicitHeight: details.implicitHeight + 2 * border.width
            color: palette.base
            border.color: palette.mid

            ScrollView {
                id: details
                anchors.fill: parent
                anchors.margins: parent.border.width

                // It can be selected and copied, to look the places up or to report them.
                TextArea {
                    id: detailsArea
                    objectName: "messageDetails"
                    readOnly: true
                    selectByMouse: true
                    wrapMode: TextEdit.Wrap
                }
            }
        }

        Button {
            Layout.alignment: Qt.AlignRight
            text: qsTr("OK")
            onClicked: messageWindow.close()
        }
    }

    Shortcut {
        sequences: ["Return", "Enter", "Escape"]
        onActivated: messageWindow.close()
    }
}
