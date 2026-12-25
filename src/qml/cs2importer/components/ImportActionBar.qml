import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

RowLayout {
    id: root

    property bool startEnabled: false
    property bool stopEnabled: false
    property string startObjectName: ""
    property string stopObjectName: ""

    signal startClicked()
    signal stopClicked()

    Layout.fillWidth: true
    Layout.preferredHeight: 36
    Layout.minimumHeight: 36
    Layout.maximumHeight: 36
    spacing: 10

    Button {
        id: startBtn
        objectName: root.startObjectName
        text: qsTr("START")
        font.bold: true
        enabled: root.startEnabled
        Layout.fillWidth: true
        Layout.fillHeight: true

        contentItem: Text {
            text: startBtn.text
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.bold: true
            color: startBtn.palette.buttonText
        }

        onClicked: root.startClicked()
    }

    Button {
        id: stopBtn
        objectName: root.stopObjectName
        text: qsTr("STOP")
        font.bold: true
        enabled: root.stopEnabled
        Layout.fillWidth: true
        Layout.fillHeight: true

        contentItem: Text {
            text: stopBtn.text
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.bold: true
            color: stopBtn.palette.buttonText
        }

        onClicked: root.stopClicked()
    }
}
