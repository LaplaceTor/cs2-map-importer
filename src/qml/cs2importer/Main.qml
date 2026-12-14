import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import "components"
import "tabs"

ApplicationWindow {
    id: window
    width: 480
    height: 700
    minimumWidth: 480
    maximumWidth: 480
    minimumHeight: 700
    maximumHeight: 700
    flags: Qt.Window | Qt.MSWindowsFixedSizeDialogHint | Qt.WindowTitleHint | Qt.WindowSystemMenuHint | Qt.WindowMinimizeButtonHint | Qt.WindowCloseButtonHint
    visible: true
    title: qsTr("CS2 IMPORTER")

    onClosing: function(closeEvent) {
        if (logWindow) {
            logWindow.closeAllToolWindows()
            logWindow.close()
        }
        Qt.quit()
    }

    background: Rectangle {
        color: window.palette.window

        Image {
            id: bgWatermarkIcon
            anchors.centerIn: parent
            width: 280
            height: 280
            source: "qrc:/icons/icon.png"
            fillMode: Image.PreserveAspectFit
            opacity: 0.33
            smooth: true
            mipmap: true
        }
    }

    property QtObject gameViewModel: gameViewModelInstance
    property QtObject logViewModel: logViewModelInstance
    property QtObject mainController: mainControllerInstance

    // Connections to C++ signals
    Connections {
        target: mainController
        function onAlertRequested(title, message) {
            alertDialog.title = title
            alertDialog.text = message
            alertDialog.open()
        }
        function onLogWindowToggleRequested() {
            logWindow.visible = !logWindow.visible
            if (logWindow.visible) {
                logWindow.raise()
                logWindow.requestActivate()
            }
        }
        function onMapMaterialsScanned(entries, extraPackArchives, warnings) {
            materialTab.addMapEntries(entries, extraPackArchives)
        }
        function onMapModelsScanned(entries, extraPackArchives, warnings) {
            modelTab.addMapEntries(entries, extraPackArchives)
        }
        function onMapParticlesScanned(entries, extraPackArchives, warnings) {
            particleTab.addMapEntries(entries, extraPackArchives)
        }
        function onMaterialSourcesScanned(acceptedPaths) {
            materialTab.addFiles(acceptedPaths)
        }
    }

    Connections {
        target: gameViewModel
        function onAlertRequested(title, message) {
            alertDialog.title = title
            alertDialog.text = message
            alertDialog.open()
        }
        function onVpkSignatureOccupied(title, message) {
            vpkConflictDialog.title = title
            vpkConflictDialog.text = message
            vpkConflictDialog.open()
        }
    }

    // Dialogs
    MessageDialog {
        id: alertDialog
        title: qsTr("Alert")
        buttons: MessageDialog.Ok
    }

    MessageDialog {
        id: vpkConflictDialog
        title: qsTr("Counter-Strike 2 is Running")
        text: qsTr("vpk.signatures is currently in use by Counter-Strike 2 or another application.\n\nPlease close Counter-Strike 2 before using CS2 Importer.")
        buttons: MessageDialog.Retry | MessageDialog.Close

        onButtonClicked: function(button, role) {
            if (button === MessageDialog.Retry) {
                if (window.gameViewModel) {
                    window.gameViewModel.retryVpkSignatureLease()
                }
            } else {
                Qt.quit()
            }
        }
        onRejected: {
            Qt.quit()
        }
    }

    MessageDialog {
        id: validateConfirmDialog
        title: qsTr("Confirm Game Validation")
        text: qsTr("Validating game files through Steam is only needed if you are certain there are corrupted or missing game files.\n\nDo you want to proceed?")
        buttons: MessageDialog.Yes | MessageDialog.No

        property var pendingCallback: null

        onButtonClicked: function(button, role) {
            if (button === MessageDialog.Yes && pendingCallback) {
                pendingCallback()
            }
            pendingCallback = null
        }
    }

    function confirmAndValidateS1() {
        validateConfirmDialog.pendingCallback = function() {
            if (window.gameViewModel) {
                window.gameViewModel.validateS1InSteam()
            }
        }
        validateConfirmDialog.open()
    }

    function confirmAndValidateS2() {
        validateConfirmDialog.pendingCallback = function() {
            if (window.gameViewModel) {
                window.gameViewModel.validateS2InSteam()
            }
        }
        validateConfirmDialog.open()
    }

    FolderDialog {
        id: s1FolderDialog
        title: qsTr("Select Source 1 Game Folder")
        onAccepted: {
            if (window.gameViewModel) {
                window.gameViewModel.selectS1Folder(selectedFolder)
            }
        }
    }

    FileDialog {
        id: s1GameInfoDialog
        title: qsTr("Select gameinfo.txt")
        nameFilters: ["gameinfo.txt"]
        onAccepted: {
            if (window.gameViewModel) {
                window.gameViewModel.selectS1Folder(selectedFile)
            }
        }
    }

    FolderDialog {
        id: s2FolderDialog
        title: qsTr("Select Source 2 Game Folder")
        onAccepted: {
            if (window.gameViewModel) {
                window.gameViewModel.selectS2Folder(selectedFolder)
            }
        }
    }

    function fileUrlToNativePath(u) {
        let s = u.toString()
        if (s.indexOf("file:///") === 0) {
            s = s.substring(8)
        } else if (s.indexOf("file://") === 0) {
            s = s.substring(7)
        }
        return decodeURIComponent(s).replace(/\//g, "\\")
    }

    FileDialog {
        id: mapFileDialog
        title: qsTr("Select VMF or BSP Map Files")
        nameFilters: ["Map files (*.vmf *.bsp)", "All files (*.*)"]
        fileMode: FileDialog.OpenFiles
        onAccepted: {
            let paths = []
            for (let i = 0; i < selectedFiles.length; ++i) {
                paths.push(window.fileUrlToNativePath(selectedFiles[i]))
            }
            mapTab.addFiles(paths)
        }
    }

    FileDialog {
        id: mdlFileDialog
        title: qsTr("Select Source 1 MDL Model Files")
        nameFilters: ["Model files (*.mdl)", "All files (*.*)"]
        fileMode: FileDialog.OpenFiles
        onAccepted: {
            let paths = []
            for (let i = 0; i < selectedFiles.length; ++i) {
                paths.push(window.fileUrlToNativePath(selectedFiles[i]))
            }
            modelTab.addFiles(paths)
        }
    }

    FolderDialog {
        id: mdlFolderDialog
        title: qsTr("Select Model Folder")
        onAccepted: {
            modelTab.addFolder(window.fileUrlToNativePath(selectedFolder))
        }
    }

    FileDialog {
        id: modelMapFileDialog
        title: qsTr("Select VMF or BSP Map Files")
        nameFilters: ["Map files (*.vmf *.bsp)", "All files (*.*)"]
        fileMode: FileDialog.OpenFiles
        onAccepted: {
            let paths = []
            for (let i = 0; i < selectedFiles.length; ++i) {
                paths.push(window.fileUrlToNativePath(selectedFiles[i]))
            }
            if (window.mainController && paths.length > 0) {
                window.mainController.scanMapModels(
                    paths,
                    window.gameViewModel ? window.gameViewModel.s1GamePath : "",
                    window.gameViewModel ? window.gameViewModel.s1GameInfoDir : ""
                )
            }
        }
    }

    FileDialog {
        id: pcfFileDialog
        title: qsTr("Select Source 1 PCF Particle Files")
        nameFilters: ["Particle files (*.pcf)", "All files (*.*)"]
        fileMode: FileDialog.OpenFiles
        onAccepted: {
            let paths = []
            for (let i = 0; i < selectedFiles.length; ++i) {
                paths.push(window.fileUrlToNativePath(selectedFiles[i]))
            }
            particleTab.addFiles(paths)
        }
    }

    FolderDialog {
        id: pcfFolderDialog
        title: qsTr("Select Particle Folder")
        onAccepted: {
            particleTab.addFolder(window.fileUrlToNativePath(selectedFolder))
        }
    }

    FileDialog {
        id: particleMapFileDialog
        title: qsTr("Select BSP Map Files")
        nameFilters: ["BSP map files (*.bsp)", "All files (*.*)"]
        fileMode: FileDialog.OpenFiles
        onAccepted: {
            let paths = []
            for (let i = 0; i < selectedFiles.length; ++i) {
                paths.push(window.fileUrlToNativePath(selectedFiles[i]))
            }
            if (window.mainController && paths.length > 0) {
                window.mainController.scanMapParticles(paths)
            }
        }
    }

    FileDialog {
        id: vmtFileDialog
        title: qsTr("Select Material Files")
        nameFilters: ["Material files (*.vmt *.vmat)", "All files (*.*)"]
        fileMode: FileDialog.OpenFiles
        onAccepted: {
            let paths = []
            for (let i = 0; i < selectedFiles.length; ++i) {
                paths.push(window.fileUrlToNativePath(selectedFiles[i]))
            }
            if (window.mainController && paths.length > 0) {
                window.mainController.scanMaterialSources(paths)
            }
        }
    }

    FolderDialog {
        id: vmtFolderDialog
        title: qsTr("Select Material Folder")
        onAccepted: {
            let folderPath = window.fileUrlToNativePath(selectedFolder)
            if (window.mainController && folderPath) {
                window.mainController.scanMaterialSources([folderPath])
            }
        }
    }

    FileDialog {
        id: materialMapFileDialog
        title: qsTr("Select VMF or BSP Map Files")
        nameFilters: ["Map files (*.vmf *.bsp)", "All files (*.*)"]
        fileMode: FileDialog.OpenFiles
        onAccepted: {
            let paths = []
            for (let i = 0; i < selectedFiles.length; ++i) {
                paths.push(window.fileUrlToNativePath(selectedFiles[i]))
            }
            if (window.mainController && paths.length > 0) {
                window.mainController.scanMapMaterials(
                    paths,
                    window.gameViewModel ? window.gameViewModel.s1GamePath : "",
                    window.gameViewModel ? window.gameViewModel.s1GameInfoDir : ""
                )
            }
        }
    }

    function showEmptyFolderAlert(extensionLabel) {
        alertDialog.title = qsTr("No Matching Files Found")
        alertDialog.text = qsTr("No %1 files were found in the selected folder or dropped items.").arg(extensionLabel)
        alertDialog.open()
    }

    // Standalone Log Window instance
    LogWindow {
        id: logWindow
        transientParent: null
        logViewModel: window.logViewModel
    }

    // Main UI Layout
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 6

        // Top Navigation TabBar
        TabBar {
            id: navTabBar
            Layout.fillWidth: true
            enabled: !(window.mainController && (window.mainController.isProcessing || window.mainController.isScanningMap || window.mainController.isScanningMaterials))
            currentIndex: window.mainController ? window.mainController.activeTab : 0

            onCurrentIndexChanged: {
                if (window.mainController) {
                    window.mainController.setActiveTab(currentIndex)
                }
            }

            TabButton {
                text: qsTr("Map")
                font.pixelSize: 13
                implicitHeight: 25
                topPadding: 6
                bottomPadding: 6
            }
            TabButton {
                text: qsTr("Model")
                font.pixelSize: 13
                implicitHeight: 25
                topPadding: 6
                bottomPadding: 6
            }
            TabButton {
                text: qsTr("Particle")
                font.pixelSize: 13
                implicitHeight: 25
                topPadding: 6
                bottomPadding: 6
            }
            TabButton {
                text: qsTr("Material")
                font.pixelSize: 13
                implicitHeight: 25
                topPadding: 6
                bottomPadding: 6
            }
        }

        // Shared Header Row 1: Game Selectors (Source 1 <-> Source 2)
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            GameSelectorBox {
                id: s1Box
                objectName: "sharedS1Box"
                titleText: qsTr("Source 1 Game")
                gameTypesModel: window.gameViewModel ? window.gameViewModel.s1GameTypes : []
                selectedType: window.gameViewModel ? window.gameViewModel.selectedS1Type : ""
                gamePath: window.gameViewModel ? window.gameViewModel.s1GamePath : ""
                gameTitle: window.gameViewModel ? window.gameViewModel.s1GameTitle : ""
                isValid: window.gameViewModel ? window.gameViewModel.isS1Valid : false
                isProcessing: (window.mainController ? window.mainController.isProcessing : false) || (window.gameViewModel ? window.gameViewModel.isDetecting : false)
                Layout.fillWidth: true
                Layout.preferredWidth: 1

                onTypeSelected: function(typeName) {
                    if (window.gameViewModel) {
                        window.gameViewModel.setSelectedS1Type(typeName)
                    }
                }
                onBrowseClicked: {
                    if (window.gameViewModel && (window.gameViewModel.selectedS1Type.toLowerCase() === "custom" || window.gameViewModel.selectedS1Type.toLowerCase() === "other")) {
                        s1GameInfoDialog.open()
                    } else {
                        s1FolderDialog.open()
                    }
                }
                onValidateClicked: window.confirmAndValidateS1()
            }

            Label {
                text: "➡"
                font.pixelSize: 32
                Layout.preferredWidth: 32
                Layout.alignment: Qt.AlignVCenter
                horizontalAlignment: Text.AlignHCenter
                color: palette.text
            }

            GameSelectorBox {
                id: s2Box
                objectName: "sharedS2Box"
                titleText: qsTr("Counter-Strike 2")
                gameTypesModel: window.gameViewModel ? window.gameViewModel.s2GameTypes : []
                selectedType: window.gameViewModel ? window.gameViewModel.selectedS2Type : ""
                gamePath: window.gameViewModel ? window.gameViewModel.s2GamePath : ""
                gameTitle: window.gameViewModel ? window.gameViewModel.s2GameTitle : ""
                isValid: window.gameViewModel ? window.gameViewModel.isS2Valid : false
                isProcessing: (window.mainController ? window.mainController.isProcessing : false) || (window.gameViewModel ? window.gameViewModel.isDetecting : false)
                Layout.fillWidth: true
                Layout.preferredWidth: 1

                onTypeSelected: function(typeName) {
                    if (window.gameViewModel) {
                        window.gameViewModel.setSelectedS2Type(typeName)
                    }
                }
                onBrowseClicked: s2FolderDialog.open()
                onValidateClicked: window.confirmAndValidateS2()
            }
        }

        // Shared Header Row 2: Addon Name row (shared across all tabs)
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 32
            spacing: 8

            Label {
                text: qsTr("ADDON NAME:")
                font.bold: true
                color: palette.windowText
                Layout.alignment: Qt.AlignVCenter
            }

            ComboBox {
                id: addonCombo
                objectName: "addonCombo"
                visible: !(window.gameViewModel && window.gameViewModel.isCreatingNewAddon)
                model: window.gameViewModel ? window.gameViewModel.s2AddonsList : []
                enabled: !(window.mainController && window.mainController.isProcessing)
                Layout.fillWidth: true
                Layout.preferredHeight: 28

                function syncCurrentIndex() {
                    if (!model || model.length === 0) {
                        currentIndex = -1
                        return
                    }
                    let selected = window.gameViewModel ? window.gameViewModel.selectedAddon : ""
                    let idx = model.indexOf(selected)
                    currentIndex = idx >= 0 ? idx : 0
                }

                Component.onCompleted: syncCurrentIndex()
                onModelChanged: syncCurrentIndex()

                Connections {
                    target: window.gameViewModel
                    function onSelectedAddonChanged() {
                        addonCombo.syncCurrentIndex()
                    }
                    function onS2AddonsListChanged() {
                        addonCombo.syncCurrentIndex()
                    }
                    function onIsCreatingNewAddonChanged() {
                        addonCombo.syncCurrentIndex()
                    }
                }

                contentItem: Text {
                    text: addonCombo.displayText
                    font: addonCombo.font
                    color: addonCombo.palette.text
                    leftPadding: 8
                    rightPadding: addonCombo.indicator ? addonCombo.indicator.width + 8 : 20
                    verticalAlignment: Text.AlignVCenter
                    horizontalAlignment: Text.AlignLeft
                    elide: Text.ElideRight
                }

                onActivated: {
                    if (window.gameViewModel) {
                        window.gameViewModel.setSelectedAddon(currentText)
                    }
                }
            }

            TextField {
                id: addonField
                objectName: "addonField"
                visible: window.gameViewModel ? window.gameViewModel.isCreatingNewAddon : false
                placeholderText: qsTr("Addon Name")
                font.pixelSize: 12
                leftPadding: 8
                rightPadding: 8
                horizontalAlignment: TextInput.AlignLeft
                verticalAlignment: TextInput.AlignVCenter
                enabled: !(window.mainController && window.mainController.isProcessing)
                Layout.fillWidth: true
                Layout.preferredHeight: 28

                function syncTextFromModel() {
                    if (!window.gameViewModel) {
                        return
                    }
                    let targetText = window.gameViewModel.isCreatingNewAddon ? window.gameViewModel.selectedAddon : ""
                    if (text !== targetText) {
                        text = targetText
                    }
                }

                Component.onCompleted: syncTextFromModel()

                Connections {
                    target: window.gameViewModel
                    function onSelectedAddonChanged() {
                        addonField.syncTextFromModel()
                    }
                    function onIsCreatingNewAddonChanged() {
                        addonField.syncTextFromModel()
                    }
                }

                onTextChanged: {
                    if (window.gameViewModel && window.gameViewModel.isCreatingNewAddon
                        && window.gameViewModel.selectedAddon !== text) {
                        window.gameViewModel.setSelectedAddon(text)
                    }
                }
            }

            StyledCheckBox {
                id: createNewCheck
                objectName: "createNewAddonCheck"
                text: qsTr("NEW")
                enabled: !(window.mainController && window.mainController.isProcessing) &&
                         (window.gameViewModel ? window.gameViewModel.s2AddonsList.length > 0 : false)
                Layout.alignment: Qt.AlignVCenter

                function syncChecked() {
                    let target = window.gameViewModel ? window.gameViewModel.isCreatingNewAddon : false
                    if (checked !== target) {
                        checked = target
                    }
                }

                Component.onCompleted: syncChecked()

                Connections {
                    target: window.gameViewModel
                    function onIsCreatingNewAddonChanged() {
                        createNewCheck.syncChecked()
                    }
                }

                onToggled: {
                    if (window.gameViewModel) {
                        window.gameViewModel.setIsCreatingNewAddon(checked)
                    }
                }
            }
        }

        // Center Content Stack
        StackLayout {
            id: contentStack
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: navTabBar.currentIndex

            MapTab {
                id: mapTab
                gameViewModel: window.gameViewModel
                mainController: window.mainController

                onRequestBrowseMap: mapFileDialog.open()
            }

            ModelTab {
                id: modelTab
                gameViewModel: window.gameViewModel
                mainController: window.mainController

                onRequestBrowseMdl: mdlFileDialog.open()
                onRequestBrowseMdlFolder: mdlFolderDialog.open()
                onRequestBrowseMap: modelMapFileDialog.open()
                onEmptyFolderEncountered: window.showEmptyFolderAlert(".mdl")
            }

            ParticleTab {
                id: particleTab
                gameViewModel: window.gameViewModel
                mainController: window.mainController

                onRequestBrowsePcf: pcfFileDialog.open()
                onRequestBrowsePcfFolder: pcfFolderDialog.open()
                onRequestBrowseMap: particleMapFileDialog.open()
                onEmptyFolderEncountered: window.showEmptyFolderAlert(".pcf")
            }

            MaterialTab {
                id: materialTab
                gameViewModel: window.gameViewModel
                mainController: window.mainController

                onRequestBrowseVmt: vmtFileDialog.open()
                onRequestBrowseVmtFolder: vmtFolderDialog.open()
                onRequestBrowseMap: materialMapFileDialog.open()
                onEmptyFolderEncountered: window.showEmptyFolderAlert(".vmt / .vmat")
            }
        }

        // Bottom Footer Bar
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 24

            // Left: Fixed-width Theme Button
            Button {
                id: themeButton
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                width: 96
                height: 24
                implicitHeight: 24
                font.pixelSize: 11
                text: {
                    if (!window.mainController) return qsTr("Theme:System")
                    if (window.mainController.theme === "light") return qsTr("Theme:Light")
                    if (window.mainController.theme === "dark") return qsTr("Theme:Dark")
                    return qsTr("Theme:System")
                }
                onClicked: {
                    if (window.mainController) {
                        window.mainController.cycleTheme()
                    }
                }
            }

            // Center: Check Update Button strictly centered
            Button {
                id: checkUpdateButton
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Check Update")
                enabled: !(window.mainController && window.mainController.isProcessing)
                height: 24
                implicitHeight: 24
                font.pixelSize: 11
                onClicked: {
                    if (window.mainController) {
                        window.mainController.checkForUpdates()
                    }
                }
            }

            // Version Label follows immediately after Check Update
            Label {
                id: versionLabel
                anchors.left: checkUpdateButton.right
                anchors.leftMargin: 6
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("v%1").arg(window.mainController ? window.mainController.appVersion : "2.0.0-dev")
                font.pixelSize: 11
                color: palette.placeholderText
            }

            // Right: Fixed-width LOG Button
            Button {
                id: logButton
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                width: 55
                height: 24
                implicitHeight: 24
                font.pixelSize: 11
                text: qsTr("LOG")
                highlighted: logWindow.visible

                onClicked: {
                    logWindow.visible = !logWindow.visible
                    if (logWindow.visible) {
                        logWindow.raise()
                        logWindow.requestActivate()
                    }
                }
            }
        }
    }
}
