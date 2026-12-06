#include "tracker/ui/ExportGamesDialog.hpp"

#include "tracker/domain/Rotation.hpp"
#include "tracker/export/GameExportWrite.hpp"
#include "tracker/ui/AppContext.hpp"
#include "tracker/ui/UiText.hpp"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include <filesystem>
#include <fstream>

namespace tracker::ui {
namespace {

std::string sanitizeFileStem(std::string name) {
    for (char& c : name) {
        if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' ||
            c == '>' || c == '|') {
            c = '_';
        }
    }
    if (name.empty()) return "games";
    return name;
}

}  // namespace

ExportGamesDialog::ExportGamesDialog(QWidget* parent, AppContext& ctx) : QDialog(parent), ctx_(ctx) {
    setWindowTitle(QStringLiteral("Export Games"));
    resize(560, 250);
    auto* root = new QVBoxLayout(this);
    format_ = new QComboBox(this);
    rotationLabel_ = new QLabel(QStringLiteral("Rotation:"), this);
    rotation_ = new QComboBox(this);
    fileType_ = new QComboBox(this);
    fileType_->addItems({QStringLiteral("CSV"), QStringLiteral("Excel (.xlsx)")});
    auto* form = new QFormLayout;
    form->addRow(QStringLiteral("Format:"), format_);
    form->addRow(rotationLabel_, rotation_);
    form->addRow(QStringLiteral("File type:"), fileType_);
    root->addLayout(form);

    auto formats = ctx_.formats.listByGame(ctx_.config.current().selectedGameId);
    if (formats) {
        formats_ = std::move(formats.value());
        int selected = 0;
        for (std::size_t i = 0; i < formats_.size(); ++i) {
            format_->addItem(qstr(formats_[i].name));
            if (formats_[i].id == ctx_.config.current().selectedFormatId) selected = static_cast<int>(i);
        }
        if (!formats_.empty()) format_->setCurrentIndex(selected);
    }
    refreshRotations();

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("Export"));
    root->addWidget(buttons);
    connect(format_, qOverload<int>(&QComboBox::currentIndexChanged), this,
            [this](int) { refreshRotations(); });
    connect(buttons, &QDialogButtonBox::accepted, this, [this] { onOk(); });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void ExportGamesDialog::onOk() {
    if (formats_.empty() || format_->currentIndex() < 0) {
        showError(this, QStringLiteral("Create a format first."));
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
    }
    const bool xlsx = fileType_->currentIndex() == 1;
    auto games = ctx_.games.listByFormat(format.id, rotationId);
    if (!games) {
        showError(this, qstr(games.error()));
        return;
    }
    auto decks = ctx_.decks.listByFormat(format.id, rotationId);
    if (!decks) {
        showError(this, qstr(decks.error()));
        return;
    }
    auto types = ctx_.gameTypes.listByGame(ctx_.config.current().selectedGameId);
    if (!types) {
        showError(this, qstr(types.error()));
        return;
    }
    auto rows = mapGamesForExport(games.value(), decks.value(), types.value());
    if (!rows) {
        showError(this, qstr(rows.error()));
        return;
    }
    auto bytes = xlsx ? writeGameExportXlsx(rows.value()) : writeGameExportCsv(rows.value());
    if (!bytes) {
        showError(this, qstr(bytes.error()));
        return;
    }
    const QString ext = xlsx ? QStringLiteral("xlsx") : QStringLiteral("csv");
    const QString filter = xlsx ? QStringLiteral("Excel files (*.xlsx)")
                                : QStringLiteral("CSV files (*.csv)");
    const QString suggested = qstr(sanitizeFileStem(format.name)) + QStringLiteral(".") + ext;
    QString path = QFileDialog::getSaveFileName(this, QStringLiteral("Save export file"), suggested, filter);
    if (path.isEmpty()) return;
    if (!path.endsWith(QStringLiteral(".") + ext, Qt::CaseInsensitive)) path += QStringLiteral(".") + ext;
    std::ofstream out(std::filesystem::path(path.toStdWString()), std::ios::binary);
    if (!out) {
        showError(this, QStringLiteral("Could not write the selected file."));
        return;
    }
    out.write(bytes.value().data(), static_cast<std::streamsize>(bytes.value().size()));
    if (!out) {
        showError(this, QStringLiteral("Could not write the selected file."));
        return;
    }
    const auto count = rows.value().size();
    showInfo(this,
             QStringLiteral("Exported %1 game%2.").arg(count).arg(count == 1 ? QString() : QStringLiteral("s")),
             QStringLiteral("Export complete"));
    accept();
}

void ExportGamesDialog::refreshRotations() {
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
