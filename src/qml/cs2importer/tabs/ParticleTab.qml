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
    property string selectedPcfPath: selectedFiles.length > 0 ? selectedFiles[0] : ""
    readonly property bool isBusy: root.mainController
        ? (root.mainController.isProcessing || root.mainController.isScanningMap || root.mainController.isScanningMaterials)
        : false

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
                objectName: "startBtn"
                text: qsTr("START")
                font.bold: true
                enabled: !root.isBusy &&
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
            }

            Button {
                id: stopBtn
                objectName: "stopBtn"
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
