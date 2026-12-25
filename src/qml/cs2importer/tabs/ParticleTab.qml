import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Item {
    id: root

    property QtObject gameViewModel: null
    property QtObject mainController: null
    property var selectedFiles: []
    property string selectedPcfPath: selectedFiles.length > 0 ? selectedFiles[0] : ""
    readonly property bool isBusy: root.mainController ? root.mainController.isBusy : false

    signal requestBrowsePcf()
    signal requestBrowsePcfFolder()
    signal requestBrowseMap()
    signal emptyFolderEncountered()

    function addFiles(newFiles) {
        sourceFilesBox.addFiles(newFiles)
    }

    function addFolder(folderPath) {
        return sourceFilesBox.addFolder(folderPath)
    }

    function addMapEntries(entries, extraPackArchives) {
        sourceFilesBox.addMapEntries(entries, extraPackArchives)
    }

    function activeExtraPackArchives() {
        return sourceFilesBox.activeExtraPackArchives()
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
                titleText: qsTr("PARTICLE FILES")
                files: root.selectedFiles
                allowedExtensions: [".pcf"]
                allowFolders: true
                allowMapImport: true
                mapButtonToolTip: qsTr("Import referenced particles from BSP map files")
                pathExpander: root.mainController
                enabledState: !root.isBusy
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1

                onAddRequested: root.requestBrowsePcf()
                onAddFolderRequested: root.requestBrowsePcfFolder()
                onAddFromMapRequested: root.requestBrowseMap()
                onEmptySelectionEncountered: root.emptyFolderEncountered()
                onFilesChanged: root.selectedFiles = files
                onFileRemoved: function(idx) { root.selectedFiles = files }
                onClearRequested: root.selectedFiles = []
            }

            OptionsGroupBox {
                id: optionsBox
                enabled: !root.isBusy

                StyledCheckBox {
                    id: allowDepthBlendCheck
                    objectName: "allowDepthBlendCheck"
                    width: parent.width
                    text: qsTr("Allow Depth Blend")
                    checked: true
                    ToolTip.text: qsTr("Respects $DEPTHBLEND in particle materials to smoothly feather and blend smoke, fire, and fog edges with surrounding world geometry.")
                    ToolTip.visible: hovered
                }

                StyledCheckBox {
                    id: disableDiffuseCheck
                    objectName: "disableDiffuseCheck"
                    width: parent.width
                    text: qsTr("Disable Diffuse Lighting")
                    checked: false
                    ToolTip.text: qsTr("Prevents scene lighting from tinting or darkening particle sprites, preserving their intended self-luminous or vivid colors.")
                    ToolTip.visible: hovered
                }
            }
        }

        ImportActionBar {
            startObjectName: "startBtn"
            stopObjectName: "stopBtn"
            startEnabled: !root.isBusy &&
                          (root.gameViewModel && root.gameViewModel.isS1Valid && root.gameViewModel.isS2Valid && root.selectedFiles.length > 0)
            stopEnabled: root.isBusy
            onStartClicked: {
                if (root.mainController) {
                    root.mainController.startParticleImport(
                        root.gameViewModel ? root.gameViewModel.s1GamePath : "",
                        root.gameViewModel ? root.gameViewModel.s2GamePath : "",
                        root.gameViewModel ? root.gameViewModel.selectedAddon : "",
                        root.selectedFiles,
                        allowDepthBlendCheck.checked,
                        disableDiffuseCheck.checked,
                        root.gameViewModel ? root.gameViewModel.selectedS1Type : "",
                        root.gameViewModel ? root.gameViewModel.s1GameInfoDir : "",
                        root.activeExtraPackArchives()
                    )
                }
            }
            onStopClicked: {
                if (root.mainController) {
                    root.mainController.stopImport()
                }
            }
        }
    }
}
