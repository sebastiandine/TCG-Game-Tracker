#include "tracker/ui/ImportGamesDialog.hpp"

#include "tracker/domain/DeckArchetype.hpp"
#include "tracker/domain/Format.hpp"
#include "tracker/domain/Rotation.hpp"
#include "tracker/import/GameImportParse.hpp"
#include "tracker/ports/IGameImportSink.hpp"
#include "tracker/ui/AppContext.hpp"
#include "tracker/ui/RotationFields.hpp"
#include "tracker/ui/UiText.hpp"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QProgressDialog>
#include <QPushButton>
#include <QVBoxLayout>

#include <fstream>
#include <filesystem>

namespace tracker::ui {
namespace {

std::string extensionLower(const std::filesystem::path& path) {
    std::string ext = path.extension().string();
    if (!ext.empty() && ext.front() == '.') ext.erase(ext.begin());
    for (char& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return ext;
}

QString summarize(const GameImportParseResult& parsed, const GameImportReport& report) {
    std::string text;
    if (report.aborted) text += "Import stopped.\n";
    text += "Imported " + std::to_string(report.gamesImported) + " game";
    if (report.gamesImported != 1) text += "s";
    text += ".\nCreated " + std::to_string(report.decksCreated) + " deck";
    if (report.decksCreated != 1) text += "s";
    text += ".\nCreated " + std::to_string(report.gameTypesCreated) + " game type";
    if (report.gameTypesCreated != 1) text += "s";
    text += ".";
    std::vector<GameImportIssue> skipped = parsed.issues;
    skipped.insert(skipped.end(), report.skipped.begin(), report.skipped.end());
    if (!skipped.empty()) {
        text += "\n\nSkipped " + std::to_string(skipped.size()) + " row";
        if (skipped.size() != 1) text += "s";
        text += ":";
        const std::size_t shown = std::min<std::size_t>(skipped.size(), 15);
        for (std::size_t i = 0; i < shown; ++i) {
            text += "\n  Row " + std::to_string(skipped[i].lineNumber) + ": " + skipped[i].message;
        }
        if (skipped.size() > shown) {
            text += "\n  ... and " + std::to_string(skipped.size() - shown) + " more.";
        }
    }
    return qstr(text);
}

class ArchetypePrompt : public QDialog {
public:
    ArchetypePrompt(QWidget* parent, const std::string& deckName,
                    const std::vector<DeckArchetype>& archetypes)
        : QDialog(parent) {
        setWindowTitle(QStringLiteral("New deck"));
        auto* root = new QVBoxLayout(this);
        root->addWidget(new QLabel(
            QStringLiteral("Choose an archetype for \"%1\":").arg(qstr(deckName)), this));
        choice_ = new QComboBox(this);
        for (const auto& archetype : archetypes) {
            ids_.push_back(archetype.id);
            choice_->addItem(qstr(archetype.name));
        }
        auto* form = new QFormLayout;
        form->addRow(QStringLiteral("Archetype:"), choice_);
        root->addLayout(form);
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        root->addWidget(buttons);
        connect(buttons, &QDialogButtonBox::accepted, this, [this] {
            if (choice_->currentIndex() < 0) {
                showError(this, QStringLiteral("An archetype must be selected."));
                return;
            }
            id_ = ids_[static_cast<std::size_t>(choice_->currentIndex())];
            accept();
        });
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    }
    [[nodiscard]] std::int64_t archetypeId() const noexcept { return id_; }

private:
    QComboBox* choice_{nullptr};
    std::vector<std::int64_t> ids_;
    std::int64_t id_{0};
};

class GameTypePrompt : public QDialog {
public:
    explicit GameTypePrompt(QWidget* parent, const std::string& eventName) : QDialog(parent) {
        setWindowTitle(QStringLiteral("New event"));
        auto* root = new QVBoxLayout(this);
        root->addWidget(new QLabel(
            QStringLiteral("Choose details for event \"%1\":").arg(qstr(eventName)), this));
        comp_ = new QComboBox(this);
        comp_->addItems({QStringLiteral("Competitive"), QStringLiteral("Non-Competitive")});
        comp_->setCurrentIndex(1);
        medium_ = new QComboBox(this);
        medium_->addItems({QStringLiteral("Paper"), QStringLiteral("Online")});
        medium_->setCurrentIndex(1);
        auto* form = new QFormLayout;
        form->addRow(QStringLiteral("Competitiveness:"), comp_);
        form->addRow(QStringLiteral("Medium:"), medium_);
        root->addLayout(form);
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        root->addWidget(buttons);
        connect(buttons, &QDialogButtonBox::accepted, this, [this] {
            choice_.competitiveness = comp_->currentIndex() == 0 ? Competitiveness::Competitive
                                                                 : Competitiveness::NonCompetitive;
            choice_.medium = medium_->currentIndex() == 0 ? PlayMedium::Paper : PlayMedium::Online;
            accept();
        });
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    }
    [[nodiscard]] GameTypeChoice choice() const noexcept { return choice_; }

private:
    QComboBox* comp_{nullptr};
    QComboBox* medium_{nullptr};
    GameTypeChoice choice_{};
};

class QtImportSink final : public IGameImportSink {
public:
    QtImportSink(QWidget* parent, std::vector<DeckArchetype> archetypes, QProgressDialog* progress)
        : parent_(parent), archetypes_(std::move(archetypes)), progress_(progress) {}

    Result<std::int64_t> chooseArchetype(const std::string& deckName) override {
        ArchetypePrompt dialog(parent_, deckName, archetypes_);
        if (dialog.exec() != QDialog::Accepted) {
            return Result<std::int64_t>::err("Skipped creating deck \"" + deckName + "\".");
        }
        return Result<std::int64_t>::ok(dialog.archetypeId());
    }

    Result<GameTypeChoice> chooseGameType(const std::string& eventName) override {
        GameTypePrompt dialog(parent_, eventName);
        if (dialog.exec() != QDialog::Accepted) {
            return Result<GameTypeChoice>::err("Skipped creating event \"" + eventName + "\".");
        }
        return Result<GameTypeChoice>::ok(dialog.choice());
    }

    bool onProgress(std::size_t current, std::size_t total) override {
        if (progress_ == nullptr) return true;
        progress_->setMaximum(total == 0 ? 1 : static_cast<int>(total));
        progress_->setValue(static_cast<int>(std::min(current + 1, total)));
        progress_->setLabelText(QStringLiteral("Importing game %1 of %2...")
                                    .arg(static_cast<int>(current + 1))
                                    .arg(static_cast<int>(total)));
        return !progress_->wasCanceled();
    }

private:
    QWidget* parent_;
    std::vector<DeckArchetype> archetypes_;
    QProgressDialog* progress_;
};

}  // namespace

ImportGamesDialog::ImportGamesDialog(QWidget* parent, AppContext& ctx) : QDialog(parent), ctx_(ctx) {
    setWindowTitle(QStringLiteral("Import Games"));
    resize(560, 230);
    auto* root = new QVBoxLayout(this);
    file_ = new QLineEdit(this);
    auto* browse = new QPushButton(QStringLiteral("Browse..."), this);
    auto* fileRow = new QHBoxLayout;
    fileRow->addWidget(file_, 1);
    fileRow->addWidget(browse);
    format_ = new QComboBox(this);
    rotationLabel_ = new QLabel(QStringLiteral("Rotation:"), this);
    rotation_ = new QComboBox(this);
    auto* form = new QFormLayout;
    form->addRow(QStringLiteral("File:"), fileRow);
    form->addRow(QStringLiteral("Format:"), format_);
    form->addRow(rotationLabel_, rotation_);
    root->addLayout(form);

    auto formats = ctx_.formats.listByGame(ctx_.config.current().selectedGameId);
    if (formats) {
        formats_ = std::move(formats.value());
        QStringList names;
        int selected = 0;
        for (std::size_t i = 0; i < formats_.size(); ++i) {
            names.append(qstr(formats_[i].name));
            if (formats_[i].id == ctx_.config.current().selectedFormatId) selected = static_cast<int>(i);
        }
        format_->addItems(names);
        if (!formats_.empty()) format_->setCurrentIndex(selected);
    }
    refreshRotations();

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("Import"));
    root->addWidget(buttons);
    connect(browse, &QPushButton::clicked, this, [this] { onBrowse(); });
    connect(format_, qOverload<int>(&QComboBox::currentIndexChanged), this,
            [this](int) { refreshRotations(); });
    connect(buttons, &QDialogButtonBox::accepted, this, [this] { onOk(); });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    file_->setFocus();
}

void ImportGamesDialog::onBrowse() {
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Choose import file"), QString(),
        QStringLiteral("CSV and Excel files (*.csv *.xlsx);;CSV files (*.csv);;Excel files (*.xlsx)"));
    if (!path.isEmpty()) file_->setText(path);
}

void ImportGamesDialog::onOk() {
    if (formats_.empty() || format_->currentIndex() < 0) {
        showError(this, QStringLiteral("Create a format first."));
        return;
    }
    const QString pathText = file_->text();
    if (pathText.isEmpty()) {
        showError(this, QStringLiteral("Choose a CSV or XLSX file."));
        return;
    }
    const std::filesystem::path path(pathText.toStdWString());
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        showError(this, QStringLiteral("Could not open the selected file."));
        return;
    }
    std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (!in && !in.eof()) {
        showError(this, QStringLiteral("Could not read the selected file."));
        return;
    }
    const std::string ext = extensionLower(path);
    Result<std::vector<std::vector<std::string>>> grid =
        Result<std::vector<std::vector<std::string>>>::err("Unsupported file type. Use .csv or .xlsx.");
    if (ext == "csv") grid = parseCsv(bytes);
    else if (ext == "xlsx") grid = parseXlsx(bytes);
    if (!grid) {
        showError(this, qstr(grid.error()));
        return;
    }
    auto parsed = mapGameImportTable(grid.value());
    if (!parsed) {
        showError(this, qstr(parsed.error()));
        return;
    }
    auto archetypes = ctx_.decks.listByGame(ctx_.config.current().selectedGameId);
    if (!archetypes || archetypes.value().empty()) {
        showError(this, QStringLiteral("No deck archetypes are available."));
        return;
    }
    const Format& format = formats_[static_cast<std::size_t>(format_->currentIndex())];
    std::int64_t rotationId = 0;
    if (format.rotating) {
        const int rotationIdx = rotation_->currentIndex();
        if (rotationIdx < 0 || static_cast<std::size_t>(rotationIdx) >= rotations_.size()) {
            showError(this, QStringLiteral("Choose a rotation."));
            return;
        }
        rotationId = rotations_[static_cast<std::size_t>(rotationIdx)].id;
        if (!confirmOlderRotation(this, ctx_.formats, format.id, rotationId,
                                  QStringLiteral("Import games into it anyway?"))) {
            return;
        }
    }
    const auto& rows = parsed.value().rows;
    QProgressDialog progress(QStringLiteral("Starting import..."), QStringLiteral("Cancel"), 0,
                             rows.empty() ? 1 : static_cast<int>(rows.size()), this);
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(0);
    QtImportSink sink(this, archetypes.value(), &progress);
    auto imported = ctx_.gameImport.import(format.id, ctx_.config.current().selectedGameId, rows,
                                           sink, rotationId);
    if (!imported) {
        showError(this, qstr(imported.error()));
        return;
    }
    importedFormatId_ = format.id;
    importedRotationId_ = rotationId;
    showInfo(this, summarize(parsed.value(), imported.value()), QStringLiteral("Import complete"));
    accept();
}

void ImportGamesDialog::refreshRotations() {
    rotations_.clear();
    rotation_->clear();
    const int formatIdx = format_->currentIndex();
    const bool rotating = formatIdx >= 0 &&
                          static_cast<std::size_t>(formatIdx) < formats_.size() &&
                          formats_[static_cast<std::size_t>(formatIdx)].rotating;
    rotationLabel_->setVisible(rotating);
    rotation_->setVisible(rotating);
    if (!rotating) return;
    const Format& format = formats_[static_cast<std::size_t>(formatIdx)];
    auto listed = ctx_.formats.listRotations(format.id);
    if (listed) rotations_ = std::move(listed.value());
    int selected = -1;
    const bool sameFormat = format.id == ctx_.config.current().selectedFormatId;
    for (std::size_t i = 0; i < rotations_.size(); ++i) {
        rotation_->addItem(qstr(rotations_[i].name));
        if (sameFormat && rotations_[i].id == ctx_.config.current().selectedRotationId) {
            selected = static_cast<int>(i);
        }
    }
    if (selected < 0) {
        const auto latest = latestRotation(rotations_);
        if (latest) {
            for (std::size_t i = 0; i < rotations_.size(); ++i) {
                if (rotations_[i].id == latest->id) selected = static_cast<int>(i);
            }
        }
    }
    if (selected >= 0) rotation_->setCurrentIndex(selected);
}

}  // namespace tracker::ui
