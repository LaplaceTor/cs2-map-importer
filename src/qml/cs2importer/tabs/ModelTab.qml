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
    readonly property bool isBusy: root.mainController ? root.mainController.isBusy : false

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
                onFileRemoved: function(idx) { root.selectedFiles = files }
                onClearRequested: root.selectedFiles = []
            }

            OptionsGroupBox {
                id: optionsBox
                objectName: "modelOptionsBox"
                enabled: !root.isBusy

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

        ImportActionBar {
            startObjectName: "modelStartBtn"
            stopObjectName: "modelStopBtn"
            startEnabled: !root.isBusy &&
                          (root.gameViewModel && root.gameViewModel.isS1Valid && root.gameViewModel.isS2Valid && root.selectedFiles.length > 0)
            stopEnabled: root.isBusy
            onStartClicked: {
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
            onStopClicked: {
                if (root.mainController) {
                    root.mainController.stopImport()
                }
            }
        }
    }
}
