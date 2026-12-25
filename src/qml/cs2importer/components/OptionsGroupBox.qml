import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

GroupBox {
    id: root

    property string titleText: qsTr("OPTIONS")
    default property alias content: optionsColumn.data

    title: titleText
    Layout.fillWidth: true
    Layout.fillHeight: true
    Layout.preferredWidth: 1

    label: Label {
        x: root.leftPadding
        width: root.availableWidth
        text: root.title
        font.bold: true
        horizontalAlignment: Text.AlignHCenter
        elide: Text.ElideRight
        color: root.palette.windowText
    }

    ScrollView {
        id: optionsScroll
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical.policy: ScrollBar.AsNeeded

        Column {
            id: optionsColumn
            width: optionsScroll.availableWidth
            spacing: 4
        }
    }
}
