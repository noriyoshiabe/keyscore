import QtQuick
import QtQuick.Controls

// A message with a list that can be long, such as the warnings of the files that open.
// MessageDialog shows its details only in a dialog drawn by Qt on macOS, so this window takes the style of the platform instead.
Window {
    id: messageWindow

    property alias text: textLabel.text
    property alias informativeText: informativeLabel.text
    property alias detailedText: detailsArea.text

    readonly property int margin: 20
    readonly property int spacing: 12
    readonly property real contentWidth: width - 2 * margin

    width: 560
    height: 440
    minimumWidth: 360
    minimumHeight: 200
    title: Qt.application.name
    flags: Qt.Dialog
    modality: Qt.ApplicationModal
    color: palette.window

    // Shows the window with the height of the message, up to the most that the screen can show well.
    // The details scroll past that.
    // The height is set before the window shows: on macOS, a window that grows while it is shown can leave the details blank until the next resize.
    // So nothing here depends on what is laid out only in a shown window: a layout, or the width of the content item.
    // The items take their widths from the window, and detailsMeasure stands for the TextArea, whose width the ScrollView sets later.
    function open() {
        let details = detailsMeasure.implicitHeight + detailsArea.topPadding + detailsArea.bottomPadding + 2 * frame.border.width
        let others = margin + textLabel.height + spacing + (informativeLabel.visible ? informativeLabel.height + spacing : 0) + spacing + okButton.height + margin
        height = Math.min(others + details, Screen.desktopAvailableHeight * 0.7)
        show()
        requestActivate()
    }

    Label {
        id: textLabel
        x: messageWindow.margin
        width: messageWindow.contentWidth
        anchors.top: parent.top
        anchors.topMargin: messageWindow.margin
        font.bold: true
        wrapMode: Text.Wrap
    }

    Label {
        id: informativeLabel
        x: messageWindow.margin
        width: messageWindow.contentWidth
        anchors.top: textLabel.bottom
        anchors.topMargin: messageWindow.spacing
        wrapMode: Text.Wrap
        visible: text !== ""
    }

    // The frame is a Rectangle around the ScrollView, because the macOS style does not let a TextArea take another background.
    Rectangle {
        id: frame
        x: messageWindow.margin
        width: messageWindow.contentWidth
        anchors.top: informativeLabel.visible ? informativeLabel.bottom : textLabel.bottom
        anchors.bottom: okButton.top
        anchors.topMargin: messageWindow.spacing
        anchors.bottomMargin: messageWindow.spacing
        color: palette.base
        border.color: palette.mid

        ScrollView {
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

    Text {
        id: detailsMeasure
        visible: false
        width: messageWindow.contentWidth - 2 * frame.border.width - detailsArea.leftPadding - detailsArea.rightPadding
        text: detailsArea.text
        font: detailsArea.font
        wrapMode: Text.Wrap
    }

    Button {
        id: okButton
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: messageWindow.margin
        text: qsTr("OK")
        onClicked: messageWindow.close()
    }

    Shortcut {
        sequences: ["Return", "Enter", "Escape"]
        onActivated: messageWindow.close()
    }
}
