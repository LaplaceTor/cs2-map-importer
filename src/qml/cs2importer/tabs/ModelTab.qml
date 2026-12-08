import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Item {
    id: root

    property QtObject gameViewModel: null
    property QtObject mainController: null
    property var selectedFiles: []
    property string selectedMdlPath: selectedFiles.length > 0 ? selectedFiles[0] : ""

    signal requestBrowseMdl()
    signal requestBrowseMdlFolder()
    signal emptyFolderEncountered()

    function addFiles(newFiles) {
        sourceFilesBox.addFiles(newFiles)
    }

    function addFolder(folderPath) {
        return sourceFilesBox.addFolder(folderPath)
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
                titleText: qsTr("MODEL FILES")
                files: root.selectedFiles
                allowedExtensions: [".mdl"]
                allowFolders: true
                pathExpander: root.mainController
                enabledState: !(root.mainController && root.mainController.isProcessing)
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1

                onAddRequested: root.requestBrowseMdl()
                onAddFolderRequested: root.requestBrowseMdlFolder()
                onEmptySelectionEncountered: root.emptyFolderEncountered()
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
                            width: parent.width
                            text: qsTr("Skip Animation Import (-skipcommondmxwrite)")
                            checked: false
                            ToolTip.text: qsTr("Converts only the static 3D mesh model without extracting skeletal animations (.dmx files), significantly accelerating conversion.")
                            ToolTip.visible: hovered
                        }

                        StyledCheckBox {
                            width: parent.width
                            text: qsTr("Convert Coordinate (Y-Up to Z-Up) (-YupToZup)")
                            checked: false
                            ToolTip.text: qsTr("Transforms the model's base pose from Y-axis Up (Source 1/Maya) to Z-axis Up (Source 2 standard) to fix lying-down or rotated models.")
                            ToolTip.visible: hovered
                        }

                        StyledCheckBox {
                            width: parent.width
                            text: qsTr("Override \"lean\" Sequence (-overridelean)")
                            checked: false
                            ToolTip.text: qsTr("Overrides directional leaning animation sequences for characters or weapons with standard default poses.")
                            ToolTip.visible: hovered
                        }

                        StyledCheckBox {
                            width: parent.width
                            text: qsTr("Use Studiohdr Bounds (-header_hull_bounds)")
                            checked: false
                            ToolTip.text: qsTr("Uses the bounding box dimensions defined in the MDL studio header directly, rather than calculating boundaries from collision physics hulls.")
                            ToolTip.visible: hovered
                        }

                        StyledCheckBox {
                            width: parent.width
                            text: qsTr("Import All LODs (-lods)")
                            checked: false
                            ToolTip.text: qsTr("Imports all distance-based Level-of-Detail meshes (LOD 0, 1, 2...). When unchecked, only the highest detail LOD 0 is imported.")
                            ToolTip.visible: hovered
                        }

                        StyledCheckBox {
                            width: parent.width
                            text: qsTr("Export Weapon Anim Prefab (-write_weapon_anim_prefab)")
                            checked: false
                            ToolTip.text: qsTr("Writes weapon animation sequences and bone weightlists into a reusable prefab file, prefixing each entry with the weapon filename.")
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
