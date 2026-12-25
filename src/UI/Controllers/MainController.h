#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <memory>

#include "Application/Material/MaterialConvertDTOs.h"
#include "Application/Material/MaterialConvertService.h"
#include "Application/Model/ModelImportDTOs.h"
#include "Application/Model/ModelImportService.h"
#include "Application/Particle/ParticleImportDTOs.h"
#include "Application/Particle/ParticleImportService.h"

namespace UI::ViewModels {
class LogViewModel;
}

namespace UI::Controllers {

class MainController : public QObject {
    Q_OBJECT

    Q_PROPERTY(int activeTab READ activeTab WRITE setActiveTab NOTIFY activeTabChanged)
    Q_PROPERTY(QString theme READ theme WRITE setTheme NOTIFY themeChanged)
    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    Q_PROPERTY(bool isProcessing READ isProcessing NOTIFY isProcessingChanged)
    Q_PROPERTY(bool isScanningMap READ isScanningMap NOTIFY isScanningMapChanged)
    Q_PROPERTY(bool isScanningMaterials READ isScanningMaterials NOTIFY isScanningMaterialsChanged)
    Q_PROPERTY(bool isBusy READ isBusy NOTIFY isBusyChanged)
    Q_PROPERTY(bool canStart READ canStart NOTIFY canStartChanged)

public:
    explicit MainController(UI::ViewModels::LogViewModel* logViewModel = nullptr, QObject* parent = nullptr);
    ~MainController() override;

    /**
     * @brief Cancels all cooperative background operations owned by this controller.
     * Invoked by the composition root during application shutdown, before the
     * worker thread pool is drained.
     */
    void cancelAllOperations();

    void setLogViewModel(UI::ViewModels::LogViewModel* logViewModel) noexcept { m_logViewModel = logViewModel; }
    UI::ViewModels::LogViewModel* logViewModel() const noexcept { return m_logViewModel; }

    int activeTab() const noexcept { return m_activeTab; }

    QString theme() const noexcept { return m_theme; }
    void setTheme(const QString& themeName);

    QString appVersion() const;

    bool isProcessing() const noexcept { return m_isProcessing; }
    bool isScanningMap() const noexcept { return m_isScanningMap; }
    bool isScanningMaterials() const noexcept { return m_isScanningMaterials; }
    bool isBusy() const noexcept { return m_isProcessing || m_isScanningMap || m_isScanningMaterials; }
    bool canStart() const noexcept { return m_canStart; }

    Q_INVOKABLE QString toNativePath(const QString& pathOrUrl) const;
    Q_INVOKABLE QStringList toNativePaths(const QStringList& pathsOrUrls) const;

    Q_INVOKABLE QStringList expandSourcePaths(
        const QStringList& rawPaths,
        const QStringList& allowedExtensions) const;

    Q_INVOKABLE void scanMapParticles(
        const QStringList& mapPaths
    );

    Q_INVOKABLE void startParticleImport(
        const QString& source1GameDir,
        const QString& cs2BaseDir,
        const QString& addonName,
        const QStringList& sourcePcfPaths,
        bool allowDepthBlend,
        bool disableDiffuse,
        const QString& s1GameType = QString(),
        const QString& s1GameInfoDir = QString(),
        const QStringList& extraPackArchives = QStringList()
    );

    Q_INVOKABLE void scanMapMaterials(
        const QStringList& mapPaths,
        const QString& source1GameDir = QString(),
        const QString& s1GameInfoDir = QString()
    );

    Q_INVOKABLE void scanMaterialSources(
        const QStringList& rawPaths
    );

    Q_INVOKABLE void startMaterialConversion(
        const QString& source1GameDir,
        const QString& cs2BaseDir,
        const QString& addonName,
        const QStringList& sourceMaterialPaths,
        bool overwriteNativeAssets = false,
        const QString& s1GameType = QString(),
        const QString& s1GameInfoDir = QString(),
        const QStringList& extraPackArchives = QStringList()
    );

    Q_INVOKABLE void scanMapModels(
        const QStringList& mapPaths,
        const QString& source1GameDir = QString(),
        const QString& s1GameInfoDir = QString()
    );

    Q_INVOKABLE void startModelImport(
        const QString& source1GameDir,
        const QString& cs2BaseDir,
        const QString& addonName,
        const QStringList& sourceModelPaths,
        bool importPhysics = true,
        bool importAnimations = true,
        bool importAllLods = false,
        bool highPrecisionTangentsAndUvs = false,
        bool overwriteNativeAssets = false,
        bool skipModelMaterials = false,
        int characterRigMode = 0,
        const QString& s1GameType = QString(),
        const QString& s1GameInfoDir = QString(),
        const QStringList& extraPackArchives = QStringList()
    );

    void setParticleImportService(std::shared_ptr<Application::Particle::ParticleImportService> service) noexcept {
        m_particleImportService = std::move(service);
    }
    Application::Particle::ParticleImportService* particleImportService() const noexcept {
        return m_particleImportService.get();
    }

    void setMaterialConvertService(std::shared_ptr<Application::Material::MaterialConvertService> service) noexcept {
        m_materialConvertService = std::move(service);
    }
    Application::Material::MaterialConvertService* materialConvertService() const noexcept {
        return m_materialConvertService.get();
    }

    void setModelImportService(std::shared_ptr<Application::Model::ModelImportService> service) noexcept {
        m_modelImportService = std::move(service);
    }
    Application::Model::ModelImportService* modelImportService() const noexcept {
        return m_modelImportService.get();
    }

public slots:
    // Write accessor of the activeTab property; called directly from QML
    // (Main.qml TabBar.onCurrentIndexChanged) and enforces the isProcessing guard.
    void setActiveTab(int tab);
    void cycleTheme();
    void startImport();
    void stopImport();
    void checkForUpdates();
    void toggleLogWindow();

signals:
    void activeTabChanged();
    void themeChanged();
    void isProcessingChanged();
    void isScanningMapChanged();
    void isScanningMaterialsChanged();
    void isBusyChanged();
    void canStartChanged();
    void particleImportFailed(const QString& message);
    void materialConversionFailed(const QString& message);
    void modelImportFailed(const QString& message);
    void mapMaterialsScanned(
        const QStringList& entries,
        const QStringList& extraPackArchives,
        const QStringList& warnings);
    void mapModelsScanned(
        const QStringList& entries,
        const QStringList& extraPackArchives,
        const QStringList& warnings);
    void mapParticlesScanned(
        const QStringList& entries,
        const QStringList& extraPackArchives,
        const QStringList& warnings);
    void materialSourcesScanned(const QStringList& acceptedPaths);
    void alertRequested(const QString& title, const QString& message);
    void logWindowToggleRequested();

private:
    void applyTheme(const QString& themeName);
    void setProcessing(bool busy);
    void setScanningMap(bool busy);
    void setScanningMaterials(bool busy);

    int m_activeTab = 0; // 0: Map, 1: Model, 2: Particle, 3: Material
    QString m_theme = QStringLiteral("system");
    bool m_isProcessing = false;
    bool m_isScanningMap = false;
    bool m_isScanningMaterials = false;
    bool m_canStart = false;
    UI::ViewModels::LogViewModel* m_logViewModel = nullptr;
    std::shared_ptr<Application::Particle::ParticleImportService> m_particleImportService;
    std::shared_ptr<Application::Material::MaterialConvertService> m_materialConvertService;
    std::shared_ptr<Application::Model::ModelImportService> m_modelImportService;
};

} // namespace UI::Controllers
