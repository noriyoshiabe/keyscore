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

    width: 560
    height: 440
    minimumWidth: 360
    minimumHeight: 260
    flags: Qt.Dialog
    modality: Qt.ApplicationModal
    color: palette.window

    ColumnLayout {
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

        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true

            // It can be selected and copied, to look the places up or to report them.
            TextArea {
                id: detailsArea
                objectName: "messageDetails"
                readOnly: true
                selectByMouse: true
                wrapMode: TextEdit.Wrap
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
