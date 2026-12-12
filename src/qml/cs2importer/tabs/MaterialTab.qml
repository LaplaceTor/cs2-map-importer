import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Item {
    id: root

    property QtObject gameViewModel: null
    property QtObject mainController: null
    property var selectedFiles: []
    property var bspSourceMap: ({})
    property string selectedVmtPath: selectedFiles.length > 0 ? selectedFiles[0] : ""
    readonly property bool isBusy: root.mainController
        ? (root.mainController.isProcessing || root.mainController.isScanningMap || root.mainController.isScanningMaterials)
        : false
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
        if (!entries || entries.length === 0) {
            return
        }
        sourceFilesBox.addFiles(entries)
        if (extraPackArchives && extraPackArchives.length > 0) {
            let nextMap = Object.assign({}, root.bspSourceMap)
            for (let i = 0; i < extraPackArchives.length; ++i) {
                let bspPath = extraPackArchives[i]
                if (!bspPath) continue
                let existing = nextMap[bspPath] ? nextMap[bspPath].slice() : []
                let seen = {}
                for (let j = 0; j < existing.length; ++j) {
                    seen[existing[j]] = true
                }
                for (let k = 0; k < entries.length; ++k) {
                    let key = entries[k].toLowerCase()
                    if (!seen[key]) {
                        seen[key] = true
                        existing.push(key)
                    }
                }
                nextMap[bspPath] = existing
            }
            root.bspSourceMap = nextMap
        }
        root.pruneBspSources()
    }

    function pruneBspSources() {
        let activeKeys = {}
        for (let i = 0; i < root.selectedFiles.length; ++i) {
            activeKeys[root.selectedFiles[i].toLowerCase()] = true
        }
        let nextMap = {}
        let changed = false
        let bspPaths = Object.keys(root.bspSourceMap)
        for (let i = 0; i < bspPaths.length; ++i) {
            let bspPath = bspPaths[i]
            let tracked = root.bspSourceMap[bspPath] || []
            let remaining = []
            for (let j = 0; j < tracked.length; ++j) {
                if (activeKeys[tracked[j]]) {
                    remaining.push(tracked[j])
                }
            }
            if (remaining.length > 0) {
                nextMap[bspPath] = remaining
                if (remaining.length !== tracked.length) {
                    changed = true
                }
            } else {
                changed = true
            }
        }
        if (changed) {
            root.bspSourceMap = nextMap
        }
    }

    function activeExtraPackArchives() {
        return Object.keys(root.bspSourceMap)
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
                onFileRemoved: function(idx) {
                    root.selectedFiles = files
                    root.pruneBspSources()
                }
                onClearRequested: {
                    root.selectedFiles = []
                    root.bspSourceMap = ({})
                }
            }

            GroupBox {
                id: optionsBox
                objectName: "materialOptionsBox"
                title: qsTr("OPTIONS")
                enabled: !root.isBusy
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
            }
        }

        // Row 2: Action Buttons (START / STOP)
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            Layout.minimumHeight: 36
            Layout.maximumHeight: 36
            spacing: 10

            Button {
                id: startBtn
                objectName: "materialStartBtn"
                text: qsTr("START")
                font.bold: true
                enabled: !root.isBusy &&
                         root.selectedFiles.length > 0 &&
                         (root.gameViewModel && root.gameViewModel.isS2Valid &&
                          (!root.requiresSource1 || root.gameViewModel.isS1Valid))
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
            }

            Button {
                id: stopBtn
                objectName: "materialStopBtn"
                text: qsTr("STOP")
                font.bold: true
                enabled: root.isBusy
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
