#include "tracker/ui/DeckDelete.hpp"

#include "tracker/ui/AppContext.hpp"
#include "tracker/ui/UiText.hpp"

namespace tracker::ui {
namespace {

int countRelatedGames(AppContext& ctx, const Deck& deck, std::string& error) {
    auto games = ctx.games.listByFormat(deck.formatId, deck.rotationId);
    if (!games) {
        error = games.error();
        return 0;
    }
    int count = 0;
    for (const auto& game : games.value()) {
        if (game.deckId == deck.id || game.opponentDeckId == deck.id) ++count;
    }
    return count;
}

QString relatedGamesSentence(int count) {
    if (count == 1) return QStringLiteral("1 related game will also be deleted.");
    return QStringLiteral("%1 related games will also be deleted.").arg(count);
}

QString attachedGamesSentence(int count) {
    if (count == 1) {
        return QStringLiteral("1 game attached to this deck will also be deleted.");
    }
    return QStringLiteral("%1 games attached to this deck will also be deleted.")
        .arg(count);
}

}  // namespace

bool confirmAndDeleteDeckRow(QWidget* parent, AppContext& ctx, const Deck& deck) {
    const bool isVariant = !deck.variant.empty();
    if (!isVariant) {
        auto listed = ctx.decks.listByFormat(deck.formatId, deck.rotationId);
        if (!listed) {
            showError(parent, qstr(listed.error()));
            return false;
        }
        for (const auto& other : listed.value()) {
            if (sameText(other.name, deck.name) && !other.variant.empty()) {
                showInfo(parent,
                         QStringLiteral("Delete the variants of \"%1\" before deleting the deck.")
                             .arg(qstr(deck.name)),
                         QStringLiteral("Delete deck"));
                return false;
            }
        }
    }

    std::string listError;
    const int gameCount = countRelatedGames(ctx, deck, listError);
    if (!listError.empty()) {
        showError(parent, qstr(listError));
        return false;
    }

    const QString message = isVariant
        ? QStringLiteral("Delete the variante \"%1\" of %2? %3 This cannot be undone.")
              .arg(qstr(deck.variant), qstr(deck.name), relatedGamesSentence(gameCount))
        : QStringLiteral("Delete the deck \"%1\"? %2 This cannot be undone.")
              .arg(qstr(deck.name), attachedGamesSentence(gameCount));
    const QString caption = isVariant ? QStringLiteral("Delete variante")
                                      : QStringLiteral("Delete deck");
    if (!confirmYes(parent, message, caption)) return false;

    const auto result = isVariant ? ctx.decks.deleteVariant(deck.id)
                                  : ctx.decks.deleteDeck(deck.id);
    if (!result) {
        showError(parent, qstr(result.error()));
        return false;
    }
    return true;
}

}  // namespace tracker::ui
