#include <QCoreApplication>
#include "UI/Controllers/MainController.h"
#include "UI/ViewModels/LogViewModel.h"
#include "Application/Environment/GameEnvironmentService.h"
#include <QDir>
#include <QGuiApplication>
#include <QPointer>
#include <QQmlEngine>
#include <QStyleHints>

#ifndef APP_VERSION
#define APP_VERSION "2.0.0-dev"
#endif

namespace UI::Controllers {

namespace {

template <typename ResultT, typename SetBusyFn, typename DispatchFn, typename OnSuccessFn>
void dispatchScanOperation(
    MainController* controller,
    bool serviceAvailable,
    const QString& failTitle,
    const QString& unavailableMsg,
    const QString& defaultFailMsg,
    SetBusyFn&& setBusy,
    DispatchFn&& dispatch,
    OnSuccessFn&& onSuccess)
{
    if (!serviceAvailable) {
        emit controller->alertRequested(failTitle, unavailableMsg);
        return;
    }

    setBusy(controller, true);
    QPointer<MainController> self(controller);
    dispatch([self, failTitle, defaultFailMsg, setBusy, onSuccess = std::forward<OnSuccessFn>(onSuccess)](
                 const Core::Result<ResultT>& result) {
        if (!self) {
            return;
        }
        setBusy(self.data(), false);

        if (result.isCancelled()) {
            return;
        }
        if (result.isFailure()) {
            emit self->alertRequested(
                failTitle,
                result.message().isEmpty() ? defaultFailMsg : result.message());
            return;
        }

        onSuccess(self.data(), result.value());
    });
}

template <typename ResultT, typename SetBusyFn, typename DispatchFn, typename OnSuccessFn, typename OnFailureFn>
void dispatchImportOperation(
    MainController* controller,
    UI::ViewModels::LogViewModel* logViewModel,
    bool serviceAvailable,
    const QString& failTitle,
    const QString& unavailableMsg,
    const QString& cancelTitle,
    const QString& cancelMsg,
    const QString& defaultFailMsg,
    SetBusyFn&& setBusy,
    DispatchFn&& dispatch,
    OnSuccessFn&& onSuccess,
    OnFailureFn&& onFailure)
{
    if (logViewModel) {
        logViewModel->collapseAll();
    }

    if (!serviceAvailable) {
        onFailure(controller, unavailableMsg);
        emit controller->alertRequested(failTitle, unavailableMsg);
        return;
    }

    setBusy(controller, true);
    QPointer<MainController> self(controller);
    dispatch([self,
              failTitle,
              cancelTitle,
              cancelMsg,
              defaultFailMsg,
              setBusy,
              onSuccess = std::forward<OnSuccessFn>(onSuccess),
              onFailure = std::forward<OnFailureFn>(onFailure)](
                 const Core::Result<ResultT>& result) {
        if (!self) {
            return;
        }
        setBusy(self.data(), false);

        if (result.isSuccess()) {
            onSuccess(self.data(), result);
        } else if (result.isCancelled()) {
            emit self->alertRequested(cancelTitle, cancelMsg);
        } else {
            const QString errMsg = result.message().isEmpty() ? defaultFailMsg : result.message();
            onFailure(self.data(), errMsg);
            emit self->alertRequested(failTitle, errMsg);
        }
    });
}

} // anonymous namespace

MainController::MainController(UI::ViewModels::LogViewModel* logViewModel, QObject* parent)
    : QObject(parent)
    , m_logViewModel(logViewModel)
{
    QQmlEngine::setObjectOwnership(this, QQmlEngine::CppOwnership);
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    if (QGuiApplication::styleHints()) {
        connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this](Qt::ColorScheme) {
            if (m_theme == QStringLiteral("system")) {
                applyTheme(QStringLiteral("system"));
            }
        });
    }
#endif
}

MainController::~MainController() {
    cancelAllOperations();
    m_particleImportService.reset();
    m_materialConvertService.reset();
    m_modelImportService.reset();
}

void MainController::setProcessing(bool busy) {
    if (m_isProcessing == busy) {
        return;
    }
    const bool wasBusy = isBusy();
    m_isProcessing = busy;
    emit isProcessingChanged();
    if (wasBusy != isBusy()) {
        emit isBusyChanged();
    }
}

void MainController::setScanningMap(bool busy) {
    if (m_isScanningMap == busy) {
        return;
    }
    const bool wasBusy = isBusy();
    m_isScanningMap = busy;
    emit isScanningMapChanged();
    if (wasBusy != isBusy()) {
        emit isBusyChanged();
    }
}

void MainController::setScanningMaterials(bool busy) {
    if (m_isScanningMaterials == busy) {
        return;
    }
    const bool wasBusy = isBusy();
    m_isScanningMaterials = busy;
    emit isScanningMaterialsChanged();
    if (wasBusy != isBusy()) {
        emit isBusyChanged();
    }
}

void MainController::cancelAllOperations() {
    if (m_particleImportService && m_particleImportService->isImporting()) {
        m_particleImportService->cancelCurrentImport();
    }
    if (m_particleImportService && m_particleImportService->isScanningMap()) {
        m_particleImportService->cancelCurrentMapScan();
    }
    if (m_materialConvertService && m_materialConvertService->isConverting()) {
        m_materialConvertService->cancelCurrentConversion();
    }
    if (m_materialConvertService && m_materialConvertService->isScanningMap()) {
        m_materialConvertService->cancelCurrentMapScan();
    }
    if (m_materialConvertService && m_materialConvertService->isScanningSources()) {
        m_materialConvertService->cancelCurrentSourceScan();
    }
    if (m_modelImportService && m_modelImportService->isImporting()) {
        m_modelImportService->cancelCurrentImport();
    }
    if (m_modelImportService && m_modelImportService->isScanningMap()) {
        m_modelImportService->cancelCurrentMapScan();
    }
}

QString MainController::toNativePath(const QString& pathOrUrl) const {
    const QString cleaned = Application::Environment::GameEnvironmentService::cleanPath(pathOrUrl);
    return cleaned.isEmpty() ? QString() : QDir::toNativeSeparators(cleaned);
}

QStringList MainController::toNativePaths(const QStringList& pathsOrUrls) const {
    QStringList result;
    result.reserve(pathsOrUrls.size());
    for (const QString& item : pathsOrUrls) {
        const QString nativePath = toNativePath(item);
        if (!nativePath.isEmpty()) {
            result.append(nativePath);
        }
    }
    return result;
}

QStringList MainController::expandSourcePaths(
    const QStringList& rawPaths,
    const QStringList& allowedExtensions) const
{
    return Application::Environment::GameEnvironmentService::expandSourcePaths(
        rawPaths, allowedExtensions);
}

void MainController::setActiveTab(int tab) {
    if (isBusy()) {
        emit alertRequested(
            QCoreApplication::translate("MainController", "Task in Progress"),
            QCoreApplication::translate("MainController", "An operation is currently executing. You cannot change tabs until the current operation completes.")
        );
        return;
    }

    if (m_activeTab != tab) {
        m_activeTab = tab;
        emit activeTabChanged();
    }
}

void MainController::setTheme(const QString& themeName) {
    if (m_theme != themeName) {
        m_theme = themeName;
        applyTheme(m_theme);
        emit themeChanged();
    }
}

void MainController::cycleTheme() {
    if (m_theme == QStringLiteral("system")) {
        setTheme(QStringLiteral("light"));
    } else if (m_theme == QStringLiteral("light")) {
        setTheme(QStringLiteral("dark"));
    } else {
        setTheme(QStringLiteral("system"));
    }
}

QString MainController::appVersion() const {
    return QStringLiteral(APP_VERSION);
}

void MainController::applyTheme(const QString& themeName) {
    if (auto* hints = QGuiApplication::styleHints()) {
        if (themeName == QStringLiteral("light")) {
            hints->setColorScheme(Qt::ColorScheme::Light);
        } else if (themeName == QStringLiteral("dark")) {
            hints->setColorScheme(Qt::ColorScheme::Dark);
        } else {
            hints->setColorScheme(Qt::ColorScheme::Unknown);
        }
    }
}

void MainController::startImport() {
    if (isBusy()) {
        return;
    }
    if (m_logViewModel) {
        m_logViewModel->collapseAll();
    }
    // Placeholder for WorkflowRunner integration in Stage 4
    emit alertRequested(
        QCoreApplication::translate("MainController", "Feature in Development"),
        QCoreApplication::translate("MainController", "Import execution will be connected in the upcoming Workflow integration stage.")
    );
}

void MainController::scanMapParticles(const QStringList& mapPaths) {
    if (isBusy() || mapPaths.isEmpty()) {
        return;
    }

    Application::Particle::MapParticleScanRequest request;
    request.mapPaths = mapPaths;

    dispatchScanOperation<Application::Particle::MapParticleScanResultDTO>(
        this,
        static_cast<bool>(m_particleImportService),
        QCoreApplication::translate("MainController", "Map Scan Failed"),
        QCoreApplication::translate("MainController", "Particle import service is not available."),
        QCoreApplication::translate("MainController", "Failed to scan particles from the selected BSP map file(s)."),
        [](MainController* ctrl, bool busy) { ctrl->setScanningMap(busy); },
        [this, request = std::move(request)](auto&& cb) mutable {
            (void)m_particleImportService->scanMapParticlesAsync(request, std::forward<decltype(cb)>(cb));
        },
        [](MainController* ctrl, const Application::Particle::MapParticleScanResultDTO& data) {
            if (data.pcfRelativePaths.isEmpty()) {
                emit ctrl->alertRequested(
                    QCoreApplication::translate("MainController", "No Particles Found"),
                    QCoreApplication::translate("MainController", "No particle manifest (*_particles.txt) or embedded .pcf files were found in the selected BSP map file(s)."));
                return;
            }
            emit ctrl->mapParticlesScanned(data.pcfRelativePaths, data.extraPackArchives, data.warnings);
        });
}

void MainController::startParticleImport(
    const QString& source1GameDir,
    const QString& cs2BaseDir,
    const QString& addonName,
    const QStringList& sourcePcfPaths,
    bool allowDepthBlend,
    bool disableDiffuse,
    const QString& s1GameType,
    const QString& s1GameInfoDir,
    const QStringList& extraPackArchives)
{
    if (isBusy()) {
        return;
    }

    Application::Particle::ParticleImportRequest request;
    request.source1GameDir = source1GameDir;
    request.s1GameInfoDir = s1GameInfoDir;
    request.cs2BaseDir = cs2BaseDir;
    request.addonName = addonName;
    request.sourcePcfPaths = sourcePcfPaths;
    request.extraPackArchives = extraPackArchives;
    request.allowDepthBlend = allowDepthBlend;
    request.disableDiffuse = disableDiffuse;
    request.gameId = s1GameType;

    dispatchImportOperation<Application::Particle::ParticleImportResult>(
        this,
        m_logViewModel,
        static_cast<bool>(m_particleImportService),
        QCoreApplication::translate("MainController", "Particle Import Failed"),
        QCoreApplication::translate("MainController", "Particle import service is not available."),
        QCoreApplication::translate("MainController", "Import Cancelled"),
        QCoreApplication::translate("MainController", "Particle import was cancelled by user."),
        QCoreApplication::translate("MainController", "An error occurred during particle import."),
        [](MainController* ctrl, bool busy) { ctrl->setProcessing(busy); },
        [this, request = std::move(request)](auto&& cb) mutable {
            (void)m_particleImportService->importParticlesAsync(request, std::forward<decltype(cb)>(cb));
        },
        [](MainController* ctrl, const Core::Result<Application::Particle::ParticleImportResult>& result) {
            const auto& data = result.valueOr(Application::Particle::ParticleImportResult{});
            const QString title = (data.totalFailed > 0)
                ? QCoreApplication::translate("MainController", "Particle Import Completed with Warnings")
                : QCoreApplication::translate("MainController", "Particle Import Complete");
            emit ctrl->alertRequested(
                title,
                result.message().isEmpty()
                    ? QCoreApplication::translate("MainController", "All particles were successfully imported and compiled.")
                    : result.message());
        },
        [](MainController* ctrl, const QString& errMsg) {
            emit ctrl->particleImportFailed(errMsg);
        });
}

void MainController::scanMapMaterials(
    const QStringList& mapPaths,
    const QString& source1GameDir,
    const QString& s1GameInfoDir)
{
    if (isBusy() || mapPaths.isEmpty()) {
        return;
    }

    Application::Material::MapMaterialScanRequest request;
    request.mapPaths = mapPaths;
    request.source1GameDir = source1GameDir;
    request.s1GameInfoDir = s1GameInfoDir;

    dispatchScanOperation<Application::Material::MapMaterialScanResultDTO>(
        this,
        static_cast<bool>(m_materialConvertService),
        QCoreApplication::translate("MainController", "Map Scan Failed"),
        QCoreApplication::translate("MainController", "Material conversion service is not available."),
        QCoreApplication::translate("MainController", "Failed to scan materials from the selected map file(s)."),
        [](MainController* ctrl, bool busy) { ctrl->setScanningMap(busy); },
        [this, request = std::move(request)](auto&& cb) mutable {
            (void)m_materialConvertService->scanMapMaterialsAsync(request, std::forward<decltype(cb)>(cb));
        },
        [](MainController* ctrl, const Application::Material::MapMaterialScanResultDTO& data) {
            QStringList entries;
            entries.reserve(data.skyboxNames.size() + data.materialRelativePaths.size());
            for (const QString& sky : data.skyboxNames) {
                entries.append(QStringLiteral("[Skybox] %1").arg(sky));
            }
            for (const QString& mat : data.materialRelativePaths) {
                entries.append(mat);
            }

            if (entries.isEmpty()) {
                emit ctrl->alertRequested(
                    QCoreApplication::translate("MainController", "No Materials Found"),
                    QCoreApplication::translate("MainController", "No importable materials or skyboxes were found in the selected map file(s)."));
                return;
            }
            emit ctrl->mapMaterialsScanned(entries, data.extraPackArchives, data.warnings);
        });
}

void MainController::scanMaterialSources(const QStringList& rawPaths) {
    if (isBusy() || rawPaths.isEmpty()) {
        return;
    }

    Application::Material::MaterialSourceScanRequest request;
    request.rawPaths = rawPaths;

    dispatchScanOperation<Application::Material::MaterialSourceScanResultDTO>(
        this,
        static_cast<bool>(m_materialConvertService),
        QCoreApplication::translate("MainController", "Material Scan Failed"),
        QCoreApplication::translate("MainController", "Material conversion service is not available."),
        QCoreApplication::translate("MainController", "Failed to scan the selected material files or folders."),
        [](MainController* ctrl, bool busy) { ctrl->setScanningMaterials(busy); },
        [this, request = std::move(request)](auto&& cb) mutable {
            (void)m_materialConvertService->scanMaterialSourcesAsync(request, std::forward<decltype(cb)>(cb));
        },
        [](MainController* ctrl, const Application::Material::MaterialSourceScanResultDTO& data) {
            if (data.acceptedPaths.isEmpty()) {
                emit ctrl->alertRequested(
                    QCoreApplication::translate("MainController", "No Matching Files Found"),
                    QCoreApplication::translate(
                        "MainController",
                        "No .vmt files or legacy_import .vmat files were found in the selected files or folder."));
                return;
            }
            emit ctrl->materialSourcesScanned(data.acceptedPaths);
        });
}

void MainController::startMaterialConversion(
    const QString& source1GameDir,
    const QString& cs2BaseDir,
    const QString& addonName,
    const QStringList& sourceMaterialPaths,
    bool overwriteNativeAssets,
    const QString& s1GameType,
    const QString& s1GameInfoDir,
    const QStringList& extraPackArchives)
{
    if (isBusy()) {
        return;
    }

    Application::Material::MaterialConvertRequest request;
    request.source1GameDir = source1GameDir;
    request.s1GameInfoDir = s1GameInfoDir;
    request.cs2BaseDir = cs2BaseDir;
    request.addonName = addonName;
    request.gameId = s1GameType;
    request.extraPackArchives = extraPackArchives;
    request.preserveDetailViaComplex = true;
    request.overwriteNativeAssets = overwriteNativeAssets;
    request.compileResources = true;
    request.regularMaterialsOnly = true;

    const QString skyboxPrefix = QStringLiteral("[Skybox] ");
    for (const QString& rawItem : sourceMaterialPaths) {
        const QString item = rawItem.trimmed();
        if (item.isEmpty()) {
            continue;
        }
        if (item.startsWith(skyboxPrefix, Qt::CaseInsensitive)) {
            const QString skyName = item.mid(skyboxPrefix.size()).trimmed();
            if (!skyName.isEmpty()) {
                request.skyboxNames.append(skyName);
            }
            continue;
        }
        QString slashNorm = item;
        slashNorm.replace(u'\\', u'/');
        if (!QDir::isAbsolutePath(item)
            && !item.contains(u':')
            && slashNorm.startsWith(QStringLiteral("materials/"), Qt::CaseInsensitive)) {
            request.materialRelativePaths.append(slashNorm.toLower());
        } else {
            request.sourceMaterialPaths.append(item);
        }
    }
    request.allowExplicitSkyboxes = !request.skyboxNames.isEmpty();
    const bool hadSkyboxes = !request.skyboxNames.isEmpty();

    dispatchImportOperation<Application::Material::MaterialConvertResultDTO>(
        this,
        m_logViewModel,
        static_cast<bool>(m_materialConvertService),
        QCoreApplication::translate("MainController", "Material Conversion Failed"),
        QCoreApplication::translate("MainController", "Material conversion service is not available."),
        QCoreApplication::translate("MainController", "Conversion Cancelled"),
        QCoreApplication::translate("MainController", "Material conversion was cancelled by user."),
        QCoreApplication::translate("MainController", "An error occurred during material conversion."),
        [](MainController* ctrl, bool busy) { ctrl->setProcessing(busy); },
        [this, request = std::move(request)](auto&& cb) mutable {
            (void)m_materialConvertService->convertMaterialsAsync(request, std::forward<decltype(cb)>(cb));
        },
        [hadSkyboxes](MainController* ctrl, const Core::Result<Application::Material::MaterialConvertResultDTO>& result) {
            const auto& data = result.valueOr(Application::Material::MaterialConvertResultDTO{});
            const bool hasIssues = (data.failedCount > 0 || data.skippedUnsupported > 0);
            const QString title = hasIssues
                ? QCoreApplication::translate("MainController", "Material Conversion Completed with Warnings")
                : QCoreApplication::translate("MainController", "Material Conversion Complete");
            const QString summary = (hadSkyboxes || data.convertedSkyboxes > 0)
                ? QCoreApplication::translate(
                    "MainController",
                    "Converted materials: %1\nConverted skyboxes: %2\nCompiled: %3\nSkipped (native CS2): %4\nSkipped (unsupported): %5\nFailed: %6")
                    .arg(data.convertedMaterials)
                    .arg(data.convertedSkyboxes)
                    .arg(data.compiledCount)
                    .arg(data.skippedNative)
                    .arg(data.skippedUnsupported)
                    .arg(data.failedCount)
                : QCoreApplication::translate(
                    "MainController",
                    "Converted: %1\nCompiled: %2\nSkipped (native CS2): %3\nSkipped (unsupported): %4\nFailed: %5")
                    .arg(data.convertedMaterials)
                    .arg(data.compiledCount)
                    .arg(data.skippedNative)
                    .arg(data.skippedUnsupported)
                    .arg(data.failedCount);
            emit ctrl->alertRequested(title, summary);
        },
        [](MainController* ctrl, const QString& errMsg) {
            emit ctrl->materialConversionFailed(errMsg);
        });
}

void MainController::scanMapModels(
    const QStringList& mapPaths,
    const QString& source1GameDir,
    const QString& s1GameInfoDir)
{
    if (isBusy() || mapPaths.isEmpty()) {
        return;
    }

    Application::Model::MapModelScanRequest request;
    request.mapPaths = mapPaths;
    request.source1GameDir = source1GameDir;
    request.s1GameInfoDir = s1GameInfoDir;

    dispatchScanOperation<Application::Model::MapModelScanResultDTO>(
        this,
        static_cast<bool>(m_modelImportService),
        QCoreApplication::translate("MainController", "Map Scan Failed"),
        QCoreApplication::translate("MainController", "Model import service is not available."),
        QCoreApplication::translate("MainController", "Failed to scan models from the selected map file(s)."),
        [](MainController* ctrl, bool busy) { ctrl->setScanningMap(busy); },
        [this, request = std::move(request)](auto&& cb) mutable {
            (void)m_modelImportService->scanMapModelsAsync(request, std::forward<decltype(cb)>(cb));
        },
        [](MainController* ctrl, const Application::Model::MapModelScanResultDTO& data) {
            if (data.modelRelativePaths.isEmpty()) {
                emit ctrl->alertRequested(
                    QCoreApplication::translate("MainController", "No Models Found"),
                    QCoreApplication::translate("MainController", "No importable models were found in the selected map file(s)."));
                return;
            }
            emit ctrl->mapModelsScanned(data.modelRelativePaths, data.extraPackArchives, data.warnings);
        });
}

void MainController::startModelImport(
    const QString& source1GameDir,
    const QString& cs2BaseDir,
    const QString& addonName,
    const QStringList& sourceModelPaths,
    bool importPhysics,
    bool importAnimations,
    bool importAllLods,
    bool highPrecisionTangentsAndUvs,
    bool overwriteNativeAssets,
    bool skipModelMaterials,
    int characterRigMode,
    const QString& s1GameType,
    const QString& s1GameInfoDir,
    const QStringList& extraPackArchives)
{
    if (isBusy()) {
        return;
    }

    Application::Model::ModelImportRequest request;
    request.source1GameDir = source1GameDir;
    request.s1GameInfoDir = s1GameInfoDir;
    request.cs2BaseDir = cs2BaseDir;
    request.addonName = addonName;
    request.gameId = s1GameType;
    request.sourceModelPaths = sourceModelPaths;
    request.extraPackArchives = extraPackArchives;
    request.importPhysics = importPhysics;
    request.importAnimations = importAnimations;
    request.importAllLods = importAllLods;
    request.highPrecisionTangentsAndUvs = highPrecisionTangentsAndUvs;
    request.overwriteNativeAssets = overwriteNativeAssets;
    request.skipModelMaterials = skipModelMaterials;
    request.characterRigMode = characterRigMode;

    dispatchImportOperation<Application::Model::ModelImportResultDTO>(
        this,
        m_logViewModel,
        static_cast<bool>(m_modelImportService),
        QCoreApplication::translate("MainController", "Model Import Failed"),
        QCoreApplication::translate("MainController", "Model import service is not available."),
        QCoreApplication::translate("MainController", "Import Cancelled"),
        QCoreApplication::translate("MainController", "Model import was cancelled by user."),
        QCoreApplication::translate("MainController", "An error occurred during model import."),
        [](MainController* ctrl, bool busy) { ctrl->setProcessing(busy); },
        [this, request = std::move(request)](auto&& cb) mutable {
            (void)m_modelImportService->importModelsAsync(request, std::forward<decltype(cb)>(cb));
        },
        [](MainController* ctrl, const Core::Result<Application::Model::ModelImportResultDTO>& result) {
            const auto& data = result.valueOr(Application::Model::ModelImportResultDTO{});
            const bool hasIssues = (data.failedModels > 0 || !data.errors.isEmpty());
            const QString title = hasIssues
                ? QCoreApplication::translate("MainController", "Model Import Completed with Warnings")
                : QCoreApplication::translate("MainController", "Model Import Complete");
            const QString summary = QCoreApplication::translate(
                "MainController",
                "Converted models: %1\nConverted materials: %2\nCompiled: %3\nSkipped (native CS2): %4\nFailed: %5")
                .arg(data.convertedModels)
                .arg(data.convertedMaterials)
                .arg(data.compiledCount)
                .arg(data.skippedNative)
                .arg(data.failedModels);
            emit ctrl->alertRequested(title, summary);
        },
        [](MainController* ctrl, const QString& errMsg) {
            emit ctrl->modelImportFailed(errMsg);
        });
}

void MainController::stopImport() {
    cancelAllOperations();
}

void MainController::checkForUpdates() {
    // Placeholder for UpdateService integration in Stage 4
    emit alertRequested(
        QCoreApplication::translate("MainController", "Check for Updates"),
        QCoreApplication::translate("MainController", "You are currently running the latest development version (v%1).").arg(appVersion())
    );
}

void MainController::toggleLogWindow() {
    emit logWindowToggleRequested();
}

} // namespace UI::Controllers
