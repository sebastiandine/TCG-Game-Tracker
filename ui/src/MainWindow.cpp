#include "tracker/ui/MainWindow.hpp"

#include "tracker/domain/Rotation.hpp"
#include "tracker/domain/Selection.hpp"
#include "tracker/ui/AppContext.hpp"
#include "tracker/ui/AppVersion.hpp"
#include "tracker/ui/CreateArchetypeDialog.hpp"
#include "tracker/ui/CreateFormatDialog.hpp"
#include "tracker/ui/CreateGameTitleDialog.hpp"
#include "tracker/ui/CreateGameTypeDialog.hpp"
#include "tracker/ui/CreateRotationDialog.hpp"
#include "tracker/ui/ExportGamesDialog.hpp"
#include "tracker/ui/FormatWorkspace.hpp"
#include "tracker/ui/ImportGamesDialog.hpp"
#include "tracker/ui/RotationFields.hpp"
#include "tracker/ui/SettingsDialog.hpp"
#include "tracker/ui/Theme.hpp"
#include "tracker/ui/UiText.hpp"

#include <QAction>
#include <QActionGroup>
#include <QDialog>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QStackedWidget>
#include <QTimer>

#include <filesystem>
#include <system_error>

namespace tracker::ui {
namespace {

bool sameDataDirectory(const std::string& a, const std::string& b) {
    const std::filesystem::path left{a};
    const std::filesystem::path right{b};
    std::error_code leftEc;
    std::error_code rightEc;
    if (std::filesystem::exists(left, leftEc) && std::filesystem::exists(right, rightEc)) {
        std::error_code eqEc;
        const bool eq = std::filesystem::equivalent(left, right, eqEc);
        if (!eqEc) return eq;
    }
    return left.lexically_normal().generic_string() == right.lexically_normal().generic_string();
}

QString gameNameOf(const std::vector<GameTitle>& games, std::int64_t id) {
    for (const auto& game : games) {
        if (game.id == id) return qstr(game.name);
    }
    return {};
}

QString formatNameOf(const std::vector<Format>& formats, std::int64_t id) {
    for (const auto& format : formats) {
        if (format.id == id) return qstr(format.name);
    }
    return {};
}

}  // namespace

MainWindow::MainWindow(AppContext& ctx) : QMainWindow(nullptr), ctx_(ctx) {
    setWindowTitle(QString::fromUtf8(kAppName));
    resize(900, 600);
    buildMenus();

    stack_ = new QStackedWidget(this);
    emptyLabel_ = new QLabel(QString::fromUtf8(kAppName), stack_);
    emptyLabel_->setAlignment(Qt::AlignCenter);
    QFont font = emptyLabel_->font();
    font.setBold(true);
    font.setPointSize(font.pointSize() + 6);
    emptyLabel_->setFont(font);
    workspace_ = new FormatWorkspace(stack_, ctx_);
    stack_->addWidget(emptyLabel_);
    stack_->addWidget(workspace_);
    setCentralWidget(stack_);
    applyTheme();

    QTimer::singleShot(0, this, [this] {
        restoreSelection();
        promptExpiredRotation();
    });
}

void MainWindow::buildMenus() {
    auto* file = menuBar()->addMenu(QStringLiteral("File"));
    file->addAction(QStringLiteral("Settings..."), this, [this] { onSettings(); });
    file->addSeparator();
    file->addAction(QStringLiteral("Exit"), this, [this] { close(); });

    gamesMenu_ = menuBar()->addMenu(QStringLiteral("Games"));
    connect(gamesMenu_, &QMenu::aboutToShow, this, [this] {
        gamesMenu_->clear();
        const bool loaded = rebuildGamesMenu();
        if (!loaded) {
            gamesMenu_->addAction(QStringLiteral("(Error loading games)"))->setEnabled(false);
        } else if (loadedGames_.empty()) {
            gamesMenu_->addAction(QStringLiteral("(No games yet)"))->setEnabled(false);
        } else {
            auto* group = new QActionGroup(gamesMenu_);
            group->setExclusive(true);
            for (const auto& game : loadedGames_) {
                auto* action = gamesMenu_->addAction(qstr(game.name));
                action->setCheckable(true);
                action->setChecked(game.id == selectedGameId_);
                group->addAction(action);
                const auto id = game.id;
                connect(action, &QAction::triggered, this, [this, id] { selectGame(id); });
            }
        }
        gamesMenu_->addSeparator();
        gamesMenu_->addAction(QStringLiteral("Create Game..."), this, [this] { onCreateGame(); });
    });

    formatsMenu_ = menuBar()->addMenu(QStringLiteral("Formats"));
    connect(formatsMenu_, &QMenu::aboutToShow, this, [this] {
        formatsMenu_->clear();
        formatMenuEntries_.clear();
        const bool loaded = rebuildFormatsMenu();
        if (selectedGameId_ == 0) {
            formatsMenu_->addAction(QStringLiteral("(Select a game first)"))->setEnabled(false);
        } else if (!loaded) {
            formatsMenu_->addAction(QStringLiteral("(Error loading formats)"))->setEnabled(false);
        } else if (loadedFormats_.empty()) {
            formatsMenu_->addAction(QStringLiteral("(No formats yet)"))->setEnabled(false);
        } else {
            auto* flatGroup = new QActionGroup(formatsMenu_);
            flatGroup->setExclusive(true);
            for (const auto& format : loadedFormats_) {
                if (!format.rotating) {
                    auto* action = formatsMenu_->addAction(qstr(format.name));
                    action->setCheckable(true);
                    action->setChecked(format.id == selectedFormatId_ && selectedRotationId_ == 0);
                    flatGroup->addAction(action);
                    const FormatMenuEntry entry{format.id, 0, false, false};
                    connect(action, &QAction::triggered, this, [this, entry] {
                        selectFormat(entry.formatId, entry.rotationId);
                    });
                    continue;
                }
                auto* sub = formatsMenu_->addMenu(qstr(format.name));
                auto listed = ctx_.formats.listRotations(format.id);
                if (!listed) {
                    sub->addAction(QStringLiteral("(Error loading rotations)"))->setEnabled(false);
                    continue;
                }
                std::vector<Rotation> ordered;
                const Rotation* pinned = nullptr;
                for (const auto& rotation : listed.value()) {
                    if (format.id == selectedFormatId_ && rotation.id == selectedRotationId_) {
                        pinned = &rotation;
                        break;
                    }
                }
                if (pinned != nullptr) ordered.push_back(*pinned);
                for (const auto& rotation : listed.value()) {
                    if (pinned != nullptr && rotation.id == pinned->id) continue;
                    ordered.push_back(rotation);
                }
                auto* group = new QActionGroup(sub);
                group->setExclusive(true);
                for (const auto& rotation : ordered) {
                    auto* action = sub->addAction(qstr(rotation.name));
                    action->setCheckable(true);
                    action->setChecked(rotation.id == selectedRotationId_);
                    group->addAction(action);
                    const auto formatId = format.id;
                    const auto rotationId = rotation.id;
                    connect(action, &QAction::triggered, this, [this, formatId, rotationId] {
                        selectFormat(formatId, rotationId);
                    });
                }
                sub->addSeparator();
                const auto formatId = format.id;
                sub->addAction(QStringLiteral("New Rotation..."), this,
                               [this, formatId] { openNewRotation(formatId); });
                auto* edit = sub->addAction(QStringLiteral("Edit Rotation..."));
                const bool canEdit = format.id == selectedFormatId_ && selectedRotationId_ != 0;
                edit->setEnabled(canEdit);
                const auto editRotation = canEdit ? selectedRotationId_ : std::int64_t{0};
                connect(edit, &QAction::triggered, this, [this, formatId, editRotation] {
                    openEditRotation(formatId, editRotation);
                });
            }
        }
    });

    auto* data = menuBar()->addMenu(QStringLiteral("Data"));
    data->addAction(QStringLiteral("Import..."), this, [this] { onImportGames(); });
    data->addAction(QStringLiteral("Export..."), this, [this] { onExportGames(); });
    data->addAction(QStringLiteral("Create Format..."), this, [this] { onCreateFormat(); });
    data->addAction(QStringLiteral("Create Game Type..."), this, [this] { onCreateGameType(); });
    data->addAction(QStringLiteral("Create Archetype..."), this, [this] { onCreateArchetype(); });

    auto* help = menuBar()->addMenu(QStringLiteral("Help"));
    help->addAction(QStringLiteral("About..."), this, [this] { onAbout(); });
}

void MainWindow::applyTheme() {
    tracker::ui::applyTheme(ctx_.config.current().theme);
    if (workspace_ != nullptr) workspace_->applyTheme();
}

bool MainWindow::rebuildGamesMenu() {
    auto result = ctx_.gameTitles.listAll();
    if (!result) {
        loadedGames_.clear();
        return false;
    }
    loadedGames_ = std::move(result.value());
    bool found = false;
    for (const auto& game : loadedGames_) {
        if (game.id == selectedGameId_) found = true;
    }
    if (!found && selectedGameId_ != 0) {
        selectedGameId_ = 0;
        selectedFormatId_ = 0;
        selectedRotationId_ = 0;
        selectedRotationName_.clear();
        persistSelection();
    }
    return true;
}

bool MainWindow::rebuildFormatsMenu() {
    if (selectedGameId_ == 0) {
        loadedFormats_.clear();
        if (selectedFormatId_ != 0) {
            selectedFormatId_ = 0;
            selectedRotationId_ = 0;
            selectedRotationName_.clear();
            persistSelection();
        }
        return true;
    }
    auto result = ctx_.formats.listByGame(selectedGameId_);
    if (!result) {
        loadedFormats_.clear();
        return false;
    }
    loadedFormats_ = std::move(result.value());
    bool found = false;
    for (const auto& format : loadedFormats_) {
        if (format.id == selectedFormatId_) found = true;
    }
    if (!found && selectedFormatId_ != 0) {
        selectedFormatId_ = 0;
        selectedRotationId_ = 0;
        selectedRotationName_.clear();
        persistSelection();
    }
    return true;
}

void MainWindow::updateTitleAndEmptyState() {
    const QString gameName = gameNameOf(loadedGames_, selectedGameId_);
    const QString formatName = formatNameOf(loadedFormats_, selectedFormatId_);
    if (selectedGameId_ == 0) {
        setWindowTitle(QString::fromUtf8(kAppName));
        emptyLabel_->setText(QStringLiteral("Create or select a game to get started."));
        stack_->setCurrentWidget(emptyLabel_);
        return;
    }
    if (selectedFormatId_ == 0) {
        setWindowTitle(QStringLiteral("%1 - %2").arg(QString::fromUtf8(kAppName), gameName));
        emptyLabel_->setText(QStringLiteral("%1\nCreate or select a format.").arg(gameName));
        stack_->setCurrentWidget(emptyLabel_);
        return;
    }
    const QString rotationName = qstr(selectedRotationName_);
    if (rotationName.isEmpty()) {
        setWindowTitle(QStringLiteral("%1 - %2 - %3")
                           .arg(QString::fromUtf8(kAppName), gameName, formatName));
    } else {
        setWindowTitle(QStringLiteral("%1 - %2 - %3 - %4")
                           .arg(QString::fromUtf8(kAppName), gameName, formatName, rotationName));
    }
}

void MainWindow::restoreSelection() {
    selectedGameId_ = ctx_.config.current().selectedGameId;
    selectedFormatId_ = ctx_.config.current().selectedFormatId;
    selectedRotationId_ = ctx_.config.current().selectedRotationId;
    rebuildGamesMenu();
    selectedGameId_ = resolveSavedOrSoleId(loadedGames_, selectedGameId_);
    if (selectedGameId_ == 0) {
        selectedFormatId_ = 0;
        selectedRotationId_ = 0;
        selectedRotationName_.clear();
        loadedFormats_.clear();
        updateTitleAndEmptyState();
        persistSelection();
        return;
    }
    selectGame(selectedGameId_);
}

void MainWindow::selectGame(std::int64_t gameId) {
    selectedGameId_ = gameId;
    const std::int64_t savedRotation = selectedRotationId_;
    rebuildFormatsMenu();
    selectedFormatId_ = resolveSavedOrSoleId(loadedFormats_, selectedFormatId_);
    if (selectedFormatId_ != 0) {
        selectFormat(selectedFormatId_, savedRotation);
    } else {
        selectedRotationId_ = 0;
        selectedRotationName_.clear();
        updateTitleAndEmptyState();
        persistSelection();
    }
}

void MainWindow::selectFormat(std::int64_t formatId, std::int64_t rotationId) {
    selectedFormatId_ = formatId;
    selectedRotationId_ = 0;
    selectedRotationName_.clear();
    const Format* format = nullptr;
    for (const auto& candidate : loadedFormats_) {
        if (candidate.id == formatId) {
            format = &candidate;
            break;
        }
    }
    if (format == nullptr) {
        updateTitleAndEmptyState();
        return;
    }
    if (format->rotating) {
        auto listed = ctx_.formats.listRotations(formatId);
        if (listed && !listed.value().empty()) {
            const Rotation* chosen = nullptr;
            for (const auto& rotation : listed.value()) {
                if (rotation.id == rotationId) {
                    chosen = &rotation;
                    break;
                }
            }
            if (chosen == nullptr) {
                const auto latest = latestRotation(listed.value());
                if (latest) {
                    for (const auto& rotation : listed.value()) {
                        if (rotation.id == latest->id) {
                            chosen = &rotation;
                            break;
                        }
                    }
                }
            }
            if (chosen != nullptr) {
                selectedRotationId_ = chosen->id;
                selectedRotationName_ = chosen->name;
            }
        }
    }
    updateTitleAndEmptyState();
    stack_->setCurrentWidget(workspace_);
    workspace_->loadFormat(formatId, selectedRotationId_);
    persistSelection();
}

void MainWindow::persistSelection() {
    auto cfg = ctx_.config.current();
    if (cfg.selectedGameId == selectedGameId_ && cfg.selectedFormatId == selectedFormatId_ &&
        cfg.selectedRotationId == selectedRotationId_) {
        return;
    }
    cfg.selectedGameId = selectedGameId_;
    cfg.selectedFormatId = selectedFormatId_;
    cfg.selectedRotationId = selectedRotationId_;
    ctx_.config.store(std::move(cfg));
}

void MainWindow::onSettings() {
    const auto previousDataDir = ctx_.config.current().dataStorage;
    SettingsDialog dialog(this, ctx_.config);
    if (dialog.exec() != QDialog::Accepted) return;
    applyTheme();
    const auto& newDataDir = ctx_.config.current().dataStorage;
    if (sameDataDirectory(previousDataDir, newDataDir)) return;
    auto result = ctx_.dataDirectory.activate(std::filesystem::path(newDataDir));
    if (!result) {
        auto cfg = ctx_.config.current();
        cfg.dataStorage = previousDataDir;
        ctx_.config.store(cfg);
        showError(this, QStringLiteral("Failed to open data directory: %1").arg(qstr(result.error())));
        return;
    }
    restoreSelection();
}

void MainWindow::onAbout() {
    QMessageBox::about(this, QStringLiteral("About"),
                       QStringLiteral("%1\nVersion: %2")
                           .arg(QString::fromUtf8(kAppName), QString::fromUtf8(kAppVersion)));
}

void MainWindow::onCreateGame() {
    CreateGameTitleDialog dialog(this, ctx_.gameTitles);
    if (dialog.exec() != QDialog::Accepted) return;
    rebuildGamesMenu();
    selectedFormatId_ = 0;
    selectedRotationId_ = 0;
    selectedRotationName_.clear();
    selectGame(dialog.createdGame().id);
}

void MainWindow::onCreateFormat() {
    if (selectedGameId_ == 0) {
        showInfo(this, QStringLiteral("Create or select a game first."), QStringLiteral("No Game"));
        return;
    }
    CreateFormatDialog dialog(this, ctx_.formats, selectedGameId_);
    if (dialog.exec() != QDialog::Accepted) return;
    rebuildFormatsMenu();
    selectFormat(dialog.createdFormat().id, dialog.createdRotation().id);
}

void MainWindow::onCreateGameType() {
    if (selectedGameId_ == 0) {
        showInfo(this, QStringLiteral("Create or select a game first."), QStringLiteral("No Game"));
        return;
    }
    CreateGameTypeDialog dialog(this, ctx_.gameTypes, selectedGameId_);
    dialog.exec();
}

void MainWindow::onCreateArchetype() {
    if (selectedGameId_ == 0) {
        showInfo(this, QStringLiteral("Create or select a game first."), QStringLiteral("No Game"));
        return;
    }
    CreateArchetypeDialog dialog(this, ctx_.decks, selectedGameId_);
    if (dialog.exec() == QDialog::Accepted && selectedFormatId_ != 0) {
        workspace_->loadFormat(selectedFormatId_, selectedRotationId_);
    }
}

void MainWindow::onImportGames() {
    if (selectedGameId_ == 0) {
        showInfo(this, QStringLiteral("Create or select a game first."), QStringLiteral("No Game"));
        return;
    }
    ImportGamesDialog dialog(this, ctx_);
    if (dialog.exec() == QDialog::Accepted && dialog.importedFormatId() != 0) {
        rebuildFormatsMenu();
        selectFormat(dialog.importedFormatId(), dialog.importedRotationId());
    }
}

void MainWindow::onExportGames() {
    if (selectedGameId_ == 0) {
        showInfo(this, QStringLiteral("Create or select a game first."), QStringLiteral("No Game"));
        return;
    }
    ExportGamesDialog dialog(this, ctx_);
    dialog.exec();
}

void MainWindow::openNewRotation(std::int64_t formatId) {
    int startYear = 2026;
    int startMonth = 1;
    currentYearMonth(startYear, startMonth);
    auto listed = ctx_.formats.listRotations(formatId);
    if (listed) {
        const auto latest = latestRotation(listed.value());
        if (latest && latest->endYear && latest->endMonth) {
            monthAfter(*latest->endYear, *latest->endMonth, startYear, startMonth);
        }
    }
    CreateRotationDialog dialog(this, ctx_.formats, formatId, startYear, startMonth);
    if (dialog.exec() != QDialog::Accepted) return;
    rebuildFormatsMenu();
    selectFormat(formatId, dialog.createdRotation().id);
}

void MainWindow::openEditRotation(std::int64_t formatId, std::int64_t rotationId) {
    if (rotationId == 0) return;
    auto listed = ctx_.formats.listRotations(formatId);
    if (!listed) {
        showError(this, qstr(listed.error()));
        return;
    }
    const Rotation* existing = nullptr;
    for (const auto& rotation : listed.value()) {
        if (rotation.id == rotationId) {
            existing = &rotation;
            break;
        }
    }
    if (existing == nullptr) return;
    CreateRotationDialog dialog(this, ctx_.formats, *existing);
    if (dialog.exec() != QDialog::Accepted) return;
    rebuildFormatsMenu();
    selectFormat(formatId, dialog.createdRotation().id);
    promptExpiredRotation();
}

void MainWindow::promptExpiredRotation() {
    if (selectedFormatId_ == 0 || selectedRotationId_ == 0) return;
    const Format* format = nullptr;
    for (const auto& candidate : loadedFormats_) {
        if (candidate.id == selectedFormatId_) {
            format = &candidate;
            break;
        }
    }
    if (format == nullptr || !format->rotating) return;
    auto listed = ctx_.formats.listRotations(selectedFormatId_);
    if (!listed) return;
    const auto latest = latestRotation(listed.value());
    if (!latest || latest->expiryPrompted) return;
    int year = 2026;
    int month = 1;
    currentYearMonth(year, month);
    if (!rotationEnded(*latest, year, month)) return;
    const QString message = QStringLiteral(
                                "The rotation \"%1\" ended in %2 %3. Create a new rotation and "
                                "make it active?")
                                .arg(qstr(latest->name), monthLabel(*latest->endMonth))
                                .arg(*latest->endYear);
    const bool yes = confirmYes(this, message, QStringLiteral("Rotation ended"));
    const std::int64_t promptedId = latest->id;
    if (!yes) {
        const auto marked = ctx_.formats.markExpiryPrompted(promptedId);
        if (!marked) showError(this, qstr(marked.error()));
        return;
    }
    int startYear = *latest->endYear;
    int startMonth = *latest->endMonth;
    monthAfter(*latest->endYear, *latest->endMonth, startYear, startMonth);
    CreateRotationDialog dialog(this, ctx_.formats, selectedFormatId_, startYear, startMonth);
    if (dialog.exec() != QDialog::Accepted) {
        const auto marked = ctx_.formats.markExpiryPrompted(promptedId);
        if (!marked) showError(this, qstr(marked.error()));
        return;
    }
    rebuildFormatsMenu();
    selectFormat(selectedFormatId_, dialog.createdRotation().id);
}

}  // namespace tracker::ui
