#pragma once

#include "tracker/domain/Deck.hpp"
#include "tracker/domain/Game.hpp"
#include "tracker/domain/GameType.hpp"

#include <QDialog>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

class QComboBox;
class QDateEdit;
class QLineEdit;
class QTextEdit;

namespace tracker::ui {

struct AppContext;

class GameDialog : public QDialog {
public:
    GameDialog(QWidget* parent, AppContext& ctx, std::int64_t formatId,
               const std::vector<Deck>& decks, const std::vector<GameType>& gameTypes,
               const std::optional<Game>& game, std::int64_t lastDeckId,
               std::int64_t lastGameTypeId, std::int64_t rotationId = 0);

    [[nodiscard]] const Game& savedGame() const noexcept { return saved_; }

private:
    void rebuildVariantChoice();
    void onOk();

    AppContext& ctx_;
    std::int64_t formatId_;
    std::int64_t rotationId_{0};
    std::vector<Deck> decks_;
    std::vector<GameType> gameTypes_;
    std::optional<Game> existing_;
    Game saved_;
    std::vector<std::string> deckNames_;
    std::vector<std::vector<const Deck*>> variantsByName_;

    QDateEdit* date_{nullptr};
    QComboBox* deck_{nullptr};
    QComboBox* variant_{nullptr};
    QLineEdit* opponent_{nullptr};
    QComboBox* opponentDeck_{nullptr};
    QComboBox* result_{nullptr};
    QComboBox* gameType_{nullptr};
    QTextEdit* notes_{nullptr};
};

}  // namespace tracker::ui
