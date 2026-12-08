import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Item {
    id: root

    property QtObject gameViewModel: null
    property QtObject mainController: null
    property var selectedFiles: []
    property string selectedMapPath: selectedFiles.length > 0 ? selectedFiles[0] : ""

    signal requestBrowseMap()

    function addFiles(newFiles) {
        sourceFilesBox.addFiles(newFiles)
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 6

        // Row 1: Files & Options (side-by-side)
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 8

            SourceFileListBox {
                id: sourceFilesBox
                titleText: qsTr("MAP FILES")
                files: root.selectedFiles
                allowedExtensions: [".vmf", ".bsp"]
                enabledState: !(root.mainController && root.mainController.isProcessing)
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1

                onAddRequested: root.requestBrowseMap()
                onFilesChanged: root.selectedFiles = files
                onFileRemoved: function(idx) { root.selectedFiles = files }
                onClearRequested: root.selectedFiles = []
            }

            GroupBox {
                id: optionsBox
                title: qsTr("OPTIONS")
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1

                label: Label {
                    x: optionsBox.leftPadding
                    width: optionsBox.availableWidth
                    text: optionsBox.title
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                    color: optionsBox.palette.windowText
                }

                ScrollView {
                    id: optionsScroll
                    anchors.fill: parent
                    clip: true
                    contentWidth: availableWidth
                    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                    ScrollBar.vertical.policy: ScrollBar.AsNeeded

                    Column {
                        width: optionsScroll.availableWidth
                        spacing: 4

                        StyledCheckBox {
                            id: cleanFacesCheck
                            width: parent.width
                            text: qsTr("Clean Unnecessary Faces (-usebsp)")
                            checked: true
                            ToolTip.text: qsTr("Runs the map through a special VBSP process to generate clean map geometry from brushes, removing hidden faces and stitching edges for easier editing in Hammer.\n• Preserves world (vis) and func_detail brushes for Source 2 compatibility.\n• Merges all func_instances into world geometry.\n• Note: Final geometry will be triangulated.")
                            ToolTip.visible: hovered
                        }

                        StyledCheckBox {
                            id: keepInstancesCheck
                            width: parent.width
                            text: qsTr("Preserve func_instance Sub-maps (-usebsp_nomergeinstances)")
                            checked: false
                            enabled: cleanFacesCheck.checked
                            ToolTip.text: qsTr("Generates clean map geometry while preserving func_instance sub-maps as separate entities instead of merging them into world geometry.\n• Takes longer as it runs through the import process twice.\n• Final geometry will be triangulated.\n• Requires Clean Unnecessary Faces (-usebsp) to be enabled.")
                            ToolTip.visible: hovered
                        }

                        StyledCheckBox {
                            id: keepFuncDetailCheck
                            width: parent.width
                            text: qsTr("Keep func_detail as func_brush")
                            checked: false
                            ToolTip.text: qsTr("Converts Source 1 func_detail brushes into separate func_brush entities instead of baking them into static world geometry.")
                            ToolTip.visible: hovered
                        }

                        StyledCheckBox {
                            id: skipDepsCheck
                            width: parent.width
                            text: qsTr("Skip Dependencies (Map Geometry Only)")
                            checked: false
                            ToolTip.text: qsTr("Generates only the .vmap map structure, skipping model, material, texture, and sound extraction to accelerate conversion for quick testing.")
                            ToolTip.visible: hovered
                        }
                    }
                }
            }
        }

        // Row 4: Action Buttons (START / STOP)
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            Layout.minimumHeight: 36
            Layout.maximumHeight: 36
            spacing: 10

            Button {
                id: startBtn
                text: qsTr("START")
                font.bold: true
                enabled: !(root.mainController && root.mainController.isProcessing) &&
                         (root.gameViewModel && root.gameViewModel.isS1Valid && root.gameViewModel.isS2Valid && root.selectedFiles.length > 0)
                Layout.fillWidth: true
                Layout.fillHeight: true

                contentItem: Text {
                    text: parent.text
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    font.bold: true
                    color: parent.palette.buttonText
                }

                onClicked: {
                    if (root.mainController) {
                        root.mainController.startImport()
                    }
                }
            }

            Button {
                id: stopBtn
                text: qsTr("STOP")
                font.bold: true
                enabled: root.mainController && root.mainController.isProcessing
                Layout.fillWidth: true
                Layout.fillHeight: true

                contentItem: Text {
                    text: parent.text
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    font.bold: true
                    color: parent.palette.buttonText
                }

                onClicked: {
                    if (root.mainController) {
                        root.mainController.stopImport()
                    }
                }
            }
        }
    }
}
