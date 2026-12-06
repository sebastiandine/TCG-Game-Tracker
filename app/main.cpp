#include "tracker/infra/SqliteDatabase.hpp"
#include "tracker/infra/SqliteDeckRepository.hpp"
#include "tracker/infra/SqliteFormatRepository.hpp"
#include "tracker/infra/SqliteGameRepository.hpp"
#include "tracker/infra/SqliteGameTitleRepository.hpp"
#include "tracker/infra/SqliteGameTypeRepository.hpp"
#include "tracker/infra/SqliteRotationRepository.hpp"
#include "tracker/infra/StdFileSystem.hpp"
#include "tracker/services/ConfigService.hpp"
#include "tracker/services/DataDirectoryService.hpp"
#include "tracker/services/DeckService.hpp"
#include "tracker/services/FormatService.hpp"
#include "tracker/services/GameImportService.hpp"
#include "tracker/services/GameService.hpp"
#include "tracker/services/GameTitleService.hpp"
#include "tracker/services/GameTypeService.hpp"
#include "tracker/ui/AppContext.hpp"
#include "tracker/ui/AppVersion.hpp"
#include "tracker/ui/MainWindow.hpp"
#include "tracker/ui/Theme.hpp"

#include <QApplication>
#include <QCoreApplication>
#include <QMessageBox>

#include <filesystem>
#include <memory>

int main(int argc, char** argv) {
    QApplication application(argc, argv);
    QApplication::setStyle(QStringLiteral("Fusion"));
    application.setApplicationName(QString::fromUtf8(tracker::ui::kAppName));

    const auto exeDir =
        std::filesystem::path(QCoreApplication::applicationFilePath().toStdWString()).parent_path();
    const auto configPath = exeDir / "config.json";
    const auto defaultDataDir = exeDir / "data";

    auto fs = std::make_unique<tracker::StdFileSystem>();
    auto config = std::make_unique<tracker::ConfigService>(*fs, configPath, defaultDataDir);
    auto initResult = config->initialize();
    if (!initResult) {
        QMessageBox::critical(nullptr, QStringLiteral("Startup Error"),
                              QStringLiteral("Failed to load configuration: %1")
                                  .arg(QString::fromUtf8(initResult.error().c_str())));
        return 1;
    }

    tracker::ui::applyTheme(config->current().theme);

    auto db = std::make_unique<tracker::SqliteDatabase>();
    auto dataDirectory = std::make_unique<tracker::DataDirectoryService>(*fs, *db);
    auto dbResult = dataDirectory->activate(std::filesystem::path(config->current().dataStorage));
    if (!dbResult) {
        QMessageBox::critical(nullptr, QStringLiteral("Startup Error"),
                              QStringLiteral("Failed to open data directory: %1")
                                  .arg(QString::fromUtf8(dbResult.error().c_str())));
        return 1;
    }

    auto gameTitlesRepo = std::make_unique<tracker::SqliteGameTitleRepository>(*db);
    auto gameTitles = std::make_unique<tracker::GameTitleService>(*gameTitlesRepo);
    auto formatsRepo = std::make_unique<tracker::SqliteFormatRepository>(*db);
    auto rotationsRepo = std::make_unique<tracker::SqliteRotationRepository>(*db);
    auto formats = std::make_unique<tracker::FormatService>(*formatsRepo, *rotationsRepo);
    auto decksRepo = std::make_unique<tracker::SqliteDeckRepository>(*db);
    auto decks = std::make_unique<tracker::DeckService>(*decksRepo);
    auto gameTypesRepo = std::make_unique<tracker::SqliteGameTypeRepository>(*db);
    auto gameTypes = std::make_unique<tracker::GameTypeService>(*gameTypesRepo);
    auto gamesRepo = std::make_unique<tracker::SqliteGameRepository>(*db);
    auto games = std::make_unique<tracker::GameService>(*gamesRepo);
    auto gameImport = std::make_unique<tracker::GameImportService>(*decks, *gameTypes, *games);

    tracker::ui::AppContext context{*config, *dataDirectory, *gameTitles, *formats,
                                    *decks,   *gameTypes,    *games,       *gameImport};
    tracker::ui::MainWindow window(context);
    window.showMaximized();
    return application.exec();
}
