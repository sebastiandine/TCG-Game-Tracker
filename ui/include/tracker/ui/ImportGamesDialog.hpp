#pragma once

#include "tracker/domain/Format.hpp"
#include "tracker/domain/Rotation.hpp"
#include "tracker/services/GameImportService.hpp"

#include <QDialog>

#include <cstdint>
#include <vector>

class QComboBox;
class QLabel;
class QLineEdit;

namespace tracker::ui {

struct AppContext;

class ImportGamesDialog : public QDialog {
public:
    ImportGamesDialog(QWidget* parent, AppContext& ctx);

    [[nodiscard]] std::int64_t importedFormatId() const noexcept { return importedFormatId_; }
    [[nodiscard]] std::int64_t importedRotationId() const noexcept { return importedRotationId_; }

private:
    void onBrowse();
    void onOk();
    void refreshRotations();

    AppContext& ctx_;
    std::vector<tracker::Format> formats_;
    std::vector<tracker::Rotation> rotations_;
    std::int64_t importedFormatId_{0};
    std::int64_t importedRotationId_{0};

    QLineEdit* file_{nullptr};
    QComboBox* format_{nullptr};
    QLabel* rotationLabel_{nullptr};
    QComboBox* rotation_{nullptr};
};

}  // namespace tracker::ui
