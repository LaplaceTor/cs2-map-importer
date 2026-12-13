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
    property string selectedMdlPath: selectedFiles.length > 0 ? selectedFiles[0] : ""
    readonly property bool isBusy: root.mainController
        ? (root.mainController.isProcessing || root.mainController.isScanningMap || root.mainController.isScanningMaterials)
        : false

    signal requestBrowseMdl()
    signal requestBrowseMdlFolder()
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
                objectName: "modelFilesBox"
                titleText: qsTr("MODEL FILES")
                files: root.selectedFiles
                allowedExtensions: [".mdl"]
                allowFolders: true
                allowMapImport: true
                mapButtonToolTip: qsTr("Import referenced models from VMF or BSP map files")
                pathExpander: root.mainController
                enabledState: !root.isBusy
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1

                onAddRequested: root.requestBrowseMdl()
                onAddFolderRequested: root.requestBrowseMdlFolder()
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
                objectName: "modelOptionsBox"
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
                            id: importPhysicsCheck
                            objectName: "importPhysicsCheck"
                            width: parent.width
                            text: qsTr("Import Physics Collision")
                            checked: true
                            ToolTip.text: qsTr("Imports convex collision hulls, mass properties, and ragdoll joint constraints from companion .phy files.")
                            ToolTip.visible: hovered
                        }

                        StyledCheckBox {
                            id: importAnimationsCheck
                            objectName: "importAnimationsCheck"
                            width: parent.width
                            text: qsTr("Import Animations & Flexes")
                            checked: true
                            ToolTip.text: qsTr("Imports skeletal animation sequences (including .ani and $includemodel) and facial flex blend shapes.")
                            ToolTip.visible: hovered
                        }

                        StyledCheckBox {
                            id: importAllLodsCheck
                            objectName: "importAllLodsCheck"
                            width: parent.width
                            text: qsTr("Import All LODs")
                            checked: false
                            ToolTip.text: qsTr("Imports all distance-based Level-of-Detail meshes (LOD 0, 1, 2...). When unchecked, only the highest detail LOD 0 is imported.")
                            ToolTip.visible: hovered
                        }

                        StyledCheckBox {
                            id: highPrecisionCheck
                            objectName: "highPrecisionCheck"
                            width: parent.width
                            text: qsTr("High-Precision Tangents & UVs")
                            checked: false
                            ToolTip.text: qsTr("Enables high-precision tangent frames and 32-bit texture coordinates in ModelDoc RenderMeshMarkup to reduce shading or UV quantization artifacts.")
                            ToolTip.visible: hovered
                        }

                        StyledCheckBox {
                            id: overwriteNativeCheck
                            objectName: "overwriteNativeModelsCheck"
                            width: parent.width
                            text: qsTr("Overwrite CS2 Native Assets")
                            checked: false
                            ToolTip.text: qsTr("Imports and compiles selected models and materials even if Counter-Strike 2 already ships native assets at the same relative path.")
                            ToolTip.visible: hovered
                        }

                        StyledCheckBox {
                            id: skipMaterialsCheck
                            objectName: "skipModelMaterialsCheck"
                            width: parent.width
                            text: qsTr("Skip Model Materials")
                            checked: false
                            ToolTip.text: qsTr("Skips converting referenced .vmt materials and skips resourcecompiler compilation, exporting only the FBX files and .vmdl definition.")
                            ToolTip.visible: hovered
                        }

                        Label {
                            width: parent.width
                            topPadding: 6
                            text: qsTr("Character Rig Mode:")
                            font.bold: true
                            font.pixelSize: 12
                            elide: Text.ElideRight
                            color: optionsBox.palette.windowText
                        }

                        ComboBox {
                            id: characterRigCombo
                            objectName: "characterRigModeCombo"
                            width: parent.width
                            implicitHeight: 28
                            currentIndex: 0
                            model: [
                                qsTr("Off (Keep Original Skeleton)"),
                                qsTr("Constraint Drive (CS2 Official 86-Bone)"),
                                qsTr("Direct Rebind (CS2 Official 86-Bone)")
                            ]

                            contentItem: Text {
                                text: characterRigCombo.displayText
                                font: characterRigCombo.font
                                color: characterRigCombo.palette.text
                                leftPadding: 8
                                rightPadding: characterRigCombo.indicator ? characterRigCombo.indicator.width + 8 : 20
                                verticalAlignment: Text.AlignVCenter
                                horizontalAlignment: Text.AlignLeft
                                elide: Text.ElideRight
                            }

                            ToolTip.visible: hovered
                            ToolTip.text: {
                                if (characterRigCombo.currentIndex === 1) {
                                    return qsTr("Constraint Drive: Injects the CS2 official 86-bone character skeleton (AnimGraph2 + NmSkeleton) and drives the original/custom bones via parent/orient constraints. Best for non-standard proportions or custom character rigs.")
                                }
                                if (characterRigCombo.currentIndex === 2) {
                                    return qsTr("Direct Rebind: Remaps vertex skinning weights directly onto the CS2 official 86-bone skeleton and recalculates inverse bind matrices (preserving extra hair/skirt jigglebones). Best for standard-proportion CS:GO or ValveBiped characters.")
                                }
                                return qsTr("Off: Preserves the Source 1 skeleton and animations as-is. Use this for props, weapons, and non-character models.")
                            }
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
                objectName: "modelStartBtn"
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
                        root.mainController.startModelImport(
                            root.gameViewModel ? root.gameViewModel.s1GamePath : "",
                            root.gameViewModel ? root.gameViewModel.s2GamePath : "",
                            root.gameViewModel ? root.gameViewModel.selectedAddon : "",
                            root.selectedFiles,
                            importPhysicsCheck.checked,
                            importAnimationsCheck.checked,
                            importAllLodsCheck.checked,
                            highPrecisionCheck.checked,
                            overwriteNativeCheck.checked,
                            skipMaterialsCheck.checked,
                            characterRigCombo.currentIndex,
                            root.gameViewModel ? root.gameViewModel.selectedS1Type : "",
                            root.gameViewModel ? root.gameViewModel.s1GameInfoDir : "",
                            root.activeExtraPackArchives()
                        )
                    }
                }
            }

            Button {
                id: stopBtn
                objectName: "modelStopBtn"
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
