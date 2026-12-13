#include <QGuiApplication>
#include <QLibraryInfo>
#include <QLocale>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QTranslator>
#include <QIcon>
#include <QtPlugin>
#include <memory>

#include "Application/Common/ImportPrerequisiteService.h"
#include "Application/Environment/GameEnvironmentService.h"
#include "Application/Environment/VpkSignatureLeaseService.h"
#include "Application/Logging/TaskLogService.h"
#include "Application/Material/MaterialConvertService.h"
#include "Application/Model/ModelImportService.h"
#include "Application/Package/VpkIndexService.h"
#include "Application/Particle/ParticleImportService.h"
#include "Core/Logging/ApplicationLogger.h"
#include "Core/Logging/LogManager.h"
#include "Core/Logging/TaskFileSink.h"
#include "UI/ViewModels/GameViewModel.h"
#include "UI/ViewModels/LogViewModel.h"
#include "UI/Controllers/MainController.h"

#include <QDateTime>
#include <QThreadPool>

Q_IMPORT_PLUGIN(cs2importerPlugin)

int main(int argc, char *argv[])
{
    const qint64 startupTimestamp = QDateTime::currentMSecsSinceEpoch();

    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("CS2 Importer"));
    app.setOrganizationName(QStringLiteral("LaplaceTor"));
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/icon.png")));

    // Load translations by system language before any service or QML is created.
    // Only zh_CN ships for now; Chinese locale variants all map onto it, and any
    // other locale falls back to the English source strings (no translator).
    QLocale systemLocale = QLocale::system();
    if (systemLocale.language() == QLocale::Chinese) {
        auto qtTranslator = new QTranslator(&app);
        if (qtTranslator->load(QLocale(QLocale::Chinese, QLocale::China),
                               QStringLiteral("qtbase"), QStringLiteral("_"),
                               QLibraryInfo::path(QLibraryInfo::TranslationsPath))) {
            QCoreApplication::installTranslator(qtTranslator);
        }
        auto appTranslator = new QTranslator(&app);
        if (appTranslator->load(QStringLiteral(":/i18n/cs2importer_zh_CN.qm"))) {
            QCoreApplication::installTranslator(appTranslator);
        }
    }

    // Initialize application-level logging immediately with application startup timestamp
    Core::Logging::ApplicationLogger::initialize(startupTimestamp);
    Core::Logging::ApplicationLogger::info(QStringLiteral("CS2 Importer starting up..."));

    // Register file sink for workflow tasks
    auto taskFileSink = std::make_shared<Core::Logging::TaskFileSink>();
    Core::Logging::LogManager::instance().addSink(taskFileSink);
    Core::Logging::LogManager::instance().setDefaultBlockSizeThreshold(8 * 1024);
    Core::Logging::LogManager::instance().setDefaultAutoFlushIntervalMs(50);

    QQuickStyle::setStyle(QStringLiteral("Fusion"));

    auto leaseService = std::make_shared<Application::Environment::VpkSignatureLeaseService>();
    auto gameEnvService = std::make_unique<Application::Environment::GameEnvironmentService>(leaseService);
    auto vpkIndexService = Application::Package::VpkIndexService::create();
    auto gameViewModel = std::make_unique<UI::ViewModels::GameViewModel>(gameEnvService.get());
    gameViewModel->setVpkIndexService(vpkIndexService);
    auto taskLogService = std::make_shared<Application::Logging::TaskLogService>();
    auto logViewModel = std::make_shared<UI::ViewModels::LogViewModel>(taskLogService.get());

    auto prereqService = std::make_shared<Application::Common::ImportPrerequisiteService>(leaseService, vpkIndexService);
    auto particleImportService = Application::Particle::ParticleImportService::create(prereqService);
    auto materialConvertService = Application::Material::MaterialConvertService::create(prereqService);
    auto modelImportService = Application::Model::ModelImportService::create(prereqService);

    auto mainController = std::make_unique<UI::Controllers::MainController>(logViewModel.get());
    mainController->setParticleImportService(particleImportService);
    mainController->setMaterialConvertService(materialConvertService);
    mainController->setModelImportService(modelImportService);

    logViewModel->attachToLogService(taskLogService.get());

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("gameViewModelInstance"), gameViewModel.get());
    engine.rootContext()->setContextProperty(QStringLiteral("logViewModelInstance"), logViewModel.get());
    engine.rootContext()->setContextProperty(QStringLiteral("mainControllerInstance"), mainController.get());

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
                     &app, [](QObject *obj, const QUrl &objUrl) {
        if (!obj) {
            Core::Logging::ApplicationLogger::error(QStringLiteral("Failed to load QML root object from URL: %1").arg(objUrl.toString()));
            QCoreApplication::exit(-1);
        } else {
            Core::Logging::ApplicationLogger::info(QStringLiteral("QML root object loaded successfully: %1").arg(objUrl.toString()));
        }
    }, Qt::QueuedConnection);

    engine.loadFromModule(QStringLiteral("cs2importer"), QStringLiteral("Main"));

    // Trigger non-blocking asynchronous game detection in the background
    gameViewModel->autoDetect();

    QObject::connect(&app, &QGuiApplication::aboutToQuit, [controller = mainController.get()]() {
        // Cancel cooperative work first so running workers observe cancellation promptly
        if (controller) {
            controller->cancelAllOperations();
        }
        QThreadPool::globalInstance()->clear();
        if (!QThreadPool::globalInstance()->waitForDone(3000)) {
            Core::Logging::ApplicationLogger::warning(
                QStringLiteral("Background workers did not finish within 3 s during shutdown"));
        }
    });

    const int exitCode = app.exec();

    // Final bounded grace period for cooperative workers (already cancelled above)
    QThreadPool::globalInstance()->clear();
    if (!QThreadPool::globalInstance()->waitForDone(3000)) {
        Core::Logging::ApplicationLogger::warning(
            QStringLiteral("Background workers still running after shutdown grace period"));
    }

    // Flush workflow logs and shut down application logger cleanly
    Core::Logging::LogManager::instance().flushAll();
    Core::Logging::ApplicationLogger::info(QStringLiteral("CS2 Importer shutting down..."));
    Core::Logging::ApplicationLogger::shutdown();

    return exitCode;
}
