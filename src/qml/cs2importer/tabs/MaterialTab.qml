import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Item {
    id: root

    property QtObject gameViewModel: null
    property QtObject mainController: null
    property var selectedFiles: []
    property string selectedVmtPath: selectedFiles.length > 0 ? selectedFiles[0] : ""
    readonly property bool isBusy: root.mainController ? root.mainController.isBusy : false
    readonly property bool requiresSource1: {
        for (let i = 0; i < root.selectedFiles.length; ++i) {
            let item = root.selectedFiles[i]
            if (!item || !item.toLowerCase().endsWith(".vmat")) {
                return true
            }
        }
        return false
    }

    signal requestBrowseVmt()
    signal requestBrowseVmtFolder()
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

        // Row 1: Files & Options (side-by-side 50/50)
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 8

            SourceFileListBox {
                id: sourceFilesBox
                objectName: "materialFilesBox"
                titleText: qsTr("MATERIAL FILES")
                files: root.selectedFiles
                allowedExtensions: [".vmt", ".vmat"]
                allowFolders: true
                allowMapImport: true
                useAsyncPathScan: true
                mapButtonToolTip: qsTr("Import referenced materials and skyboxes from VMF or BSP map files")
                pathExpander: root.mainController
                enabledState: !root.isBusy
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1

                onAddRequested: root.requestBrowseVmt()
                onAddFolderRequested: root.requestBrowseVmtFolder()
                onAddFromMapRequested: root.requestBrowseMap()
                onRawPathsDropped: function(rawPaths) {
                    if (root.mainController && rawPaths && rawPaths.length > 0) {
                        root.mainController.scanMaterialSources(rawPaths)
                    }
                }
                onEmptySelectionEncountered: root.emptyFolderEncountered()
                onFilesChanged: root.selectedFiles = files
                onFileRemoved: function(idx) { root.selectedFiles = files }
                onClearRequested: root.selectedFiles = []
            }

            OptionsGroupBox {
                id: optionsBox
                objectName: "materialOptionsBox"
                enabled: !root.isBusy

                StyledCheckBox {
                    id: overwriteNativeCheck
                    objectName: "overwriteNativeMaterialsCheck"
                    width: parent.width
                    text: qsTr("Overwrite CS2 Native Materials")
                    checked: false
                    ToolTip.text: qsTr("Converts selected VMT or legacy VMAT files even if Counter-Strike 2 already ships a native material at the same relative path.")
                    ToolTip.visible: hovered
                }
            }
        }

        ImportActionBar {
            startObjectName: "materialStartBtn"
            stopObjectName: "materialStopBtn"
            startEnabled: !root.isBusy &&
                          root.selectedFiles.length > 0 &&
                          (root.gameViewModel && root.gameViewModel.isS2Valid &&
                           (!root.requiresSource1 || root.gameViewModel.isS1Valid))
            stopEnabled: root.isBusy
            onStartClicked: {
                if (root.mainController) {
                    root.mainController.startMaterialConversion(
                        root.gameViewModel ? root.gameViewModel.s1GamePath : "",
                        root.gameViewModel ? root.gameViewModel.s2GamePath : "",
                        root.gameViewModel ? root.gameViewModel.selectedAddon : "",
                        root.selectedFiles,
                        overwriteNativeCheck.checked,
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
