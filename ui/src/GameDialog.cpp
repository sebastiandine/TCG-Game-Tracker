#include "tracker/ui/GameDialog.hpp"

#include "tracker/domain/DeckGroup.hpp"
#include "tracker/domain/Enums.hpp"
#include "tracker/ui/AppContext.hpp"
#include "tracker/ui/UiText.hpp"

#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QEvent>
#include <QFormLayout>
#include <QKeyEvent>
#include <QLineEdit>
#include <QTextEdit>
#include <QVBoxLayout>

#include <chrono>
#include <functional>

namespace tracker::ui {
namespace {

struct ResultScoreEntry {
    MatchResult result;
    MatchScore score;
    std::string label;
};

std::vector<ResultScoreEntry> buildResultScoreEntries() {
    std::vector<ResultScoreEntry> entries;
    for (const auto& score : allMatchScores()) {
        const MatchResult result = resultForScore(score);
        entries.push_back({result, score,
                           std::string(to_string(result)) + " (" +
                               std::string(to_string(score)) + ")"});
    }
    return entries;
}

QString foldAscii(QString text) {
    text = text.toLower();
    const std::pair<const char*, const char*> folds[] = {
        {"é", "e"}, {"è", "e"}, {"ê", "e"}, {"à", "a"},
        {"á", "a"}, {"ñ", "n"}, {"ü", "u"}, {"ö", "o"},
    };
    for (const auto& [from, to] : folds) {
        text.replace(QString::fromUtf8(from), QString::fromUtf8(to));
    }
    return text;
}

class ComboTypeahead : public QObject {
public:
    ComboTypeahead(QComboBox* combo, std::function<void()> onChanged)
        : QObject(combo), combo_(combo), onChanged_(std::move(onChanged)) {
        combo_->installEventFilter(this);
        connect(combo_, qOverload<int>(&QComboBox::activated), this, [this](int) {
            if (!ignoring_) buffer_.clear();
        });
    }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override {
        if (watched != combo_ || event->type() != QEvent::KeyPress) {
            return QObject::eventFilter(watched, event);
        }
        if (!combo_->isEnabled() || combo_->count() == 0) return false;
        auto* key = static_cast<QKeyEvent*>(event);
        if (key->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)) {
            return false;
        }
        const auto now = std::chrono::steady_clock::now();
        if (!buffer_.isEmpty() && now - lastKey_ > std::chrono::milliseconds(1000)) {
            buffer_.clear();
        }
        lastKey_ = now;

        if (key->key() == Qt::Key_Backspace) {
            if (!buffer_.isEmpty()) buffer_.chop(1);
            apply();
            return true;
        }
        switch (key->key()) {
            case Qt::Key_Tab:
            case Qt::Key_Return:
            case Qt::Key_Enter:
            case Qt::Key_Escape:
            case Qt::Key_Up:
            case Qt::Key_Down:
            case Qt::Key_Left:
            case Qt::Key_Right:
            case Qt::Key_Home:
            case Qt::Key_End:
            case Qt::Key_PageUp:
            case Qt::Key_PageDown:
            case Qt::Key_F4:
                return false;
            default:
                break;
        }
        const QString text = key->text();
        if (text.isEmpty() || text.at(0).unicode() < 32) return false;
        buffer_ += text.toLower();
        apply();
        return true;
    }

private:
    void apply() {
        const QString pref = foldAscii(buffer_);
        if (pref.isEmpty()) return;
        auto selectIndex = [this](int index) {
            if (combo_->currentIndex() == index) return;
            ignoring_ = true;
            combo_->setCurrentIndex(index);
            ignoring_ = false;
            if (onChanged_) onChanged_();
        };
        for (int i = 0; i < combo_->count(); ++i) {
            if (foldAscii(combo_->itemText(i)).startsWith(pref)) {
                selectIndex(i);
                return;
            }
        }
        for (int i = 0; i < combo_->count(); ++i) {
            if (foldAscii(combo_->itemText(i)).contains(pref)) {
                selectIndex(i);
                return;
            }
        }
    }

    QComboBox* combo_;
    std::function<void()> onChanged_;
    QString buffer_;
    std::chrono::steady_clock::time_point lastKey_{};
    bool ignoring_{false};
};

int indexOfDeckId(const std::vector<std::vector<const Deck*>>& groups, std::int64_t id) {
    for (std::size_t i = 0; i < groups.size(); ++i) {
        for (const auto* deck : groups[i]) {
            if (deck->id == id) return static_cast<int>(i);
        }
    }
    return 0;
}

}  // namespace

GameDialog::GameDialog(QWidget* parent, AppContext& ctx, std::int64_t formatId,
                       const std::vector<Deck>& decks, const std::vector<GameType>& gameTypes,
                       const std::optional<Game>& game, std::int64_t lastDeckId,
                       std::int64_t lastGameTypeId, std::int64_t rotationId)
    : QDialog(parent),
      ctx_(ctx),
      formatId_(formatId),
      rotationId_(rotationId),
      decks_(decks),
      gameTypes_(gameTypes),
      existing_(game) {
    setWindowTitle(existing_ ? QStringLiteral("Edit Game") : QStringLiteral("Add Game"));
    resize(520, 460);

    const auto groups = groupDecksByName(decks_);
    for (const auto& group : groups) {
        deckNames_.push_back(group.name);
        std::vector<const Deck*> vars;
        for (const auto& deck : decks_) {
            if (sameText(deck.name, group.name)) vars.push_back(&deck);
        }
        variantsByName_.push_back(std::move(vars));
    }

    auto* root = new QVBoxLayout(this);
    auto* form = new QFormLayout;
    date_ = new QDateEdit(QDate::currentDate(), this);
    date_->setCalendarPopup(true);
    date_->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    if (existing_) date_->setDate(QDate::fromString(qstr(existing_->playedOn), QStringLiteral("yyyy-MM-dd")));
    form->addRow(QStringLiteral("Date:"), date_);

    deck_ = new QComboBox(this);
    QStringList names;
    for (const auto& name : deckNames_) names.append(qstr(name));
    deck_->addItems(names);
    if (!deckNames_.empty()) {
        const std::int64_t seed = existing_ ? existing_->deckId : lastDeckId;
        deck_->setCurrentIndex(seed > 0 ? indexOfDeckId(variantsByName_, seed) : 0);
    }
    form->addRow(QStringLiteral("Deck:"), deck_);

    variant_ = new QComboBox(this);
    form->addRow(QStringLiteral("Variante:"), variant_);
    connect(deck_, qOverload<int>(&QComboBox::currentIndexChanged), this,
            [this](int) { rebuildVariantChoice(); });
    rebuildVariantChoice();
    const std::int64_t variantSeed = existing_ ? existing_->deckId : lastDeckId;
    if (variantSeed > 0) {
        const int nameIdx = deck_->currentIndex();
        if (nameIdx >= 0 && nameIdx < static_cast<int>(variantsByName_.size())) {
            const auto& vars = variantsByName_[static_cast<std::size_t>(nameIdx)];
            for (std::size_t i = 0; i < vars.size(); ++i) {
                if (vars[i]->id == variantSeed) {
                    variant_->setCurrentIndex(static_cast<int>(i));
                    break;
                }
            }
        }
    }

    opponentDeck_ = new QComboBox(this);
    opponentDeck_->addItems(names);
    if (!deckNames_.empty()) {
        opponentDeck_->setCurrentIndex(
            existing_ ? indexOfDeckId(variantsByName_, existing_->opponentDeckId) : 0);
    }
    form->addRow(QStringLiteral("Opponent Deck:"), opponentDeck_);

    result_ = new QComboBox(this);
    const auto entries = buildResultScoreEntries();
    QStringList resultLabels;
    for (const auto& entry : entries) resultLabels.append(qstr(entry.label));
    result_->addItems(resultLabels);
    int resultIndex = 0;
    if (existing_) {
        for (std::size_t i = 0; i < entries.size(); ++i) {
            if (entries[i].result == existing_->result && entries[i].score == existing_->score) {
                resultIndex = static_cast<int>(i);
                break;
            }
        }
    }
    result_->setCurrentIndex(resultIndex);
    form->addRow(QStringLiteral("Result:"), result_);

    gameType_ = new QComboBox(this);
    QStringList typeNames;
    for (const auto& type : gameTypes_) typeNames.append(qstr(type.name));
    gameType_->addItems(typeNames);
    if (!gameTypes_.empty()) {
        int typeIndex = 0;
        const std::int64_t typeSeed = existing_ ? existing_->gameTypeId : lastGameTypeId;
        if (typeSeed > 0) {
            for (std::size_t i = 0; i < gameTypes_.size(); ++i) {
                if (gameTypes_[i].id == typeSeed) {
                    typeIndex = static_cast<int>(i);
                    break;
                }
            }
        }
        gameType_->setCurrentIndex(typeIndex);
    }
    form->addRow(QStringLiteral("Game Type:"), gameType_);

    opponent_ = new QLineEdit(existing_ ? qstr(existing_->opponent) : QString(), this);
    form->addRow(QStringLiteral("Opponent:"), opponent_);
    notes_ = new QTextEdit(existing_ ? qstr(existing_->notes) : QString(), this);
    notes_->setFixedHeight(60);
    form->addRow(QStringLiteral("Notes:"), notes_);
    root->addLayout(form);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    root->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, [this] { onOk(); });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    new ComboTypeahead(deck_, [this] { rebuildVariantChoice(); });
    new ComboTypeahead(opponentDeck_, nullptr);
}

void GameDialog::rebuildVariantChoice() {
    if (variant_ == nullptr || deck_ == nullptr) return;
    variant_->clear();
    const int nameIdx = deck_->currentIndex();
    if (nameIdx < 0 || nameIdx >= static_cast<int>(variantsByName_.size())) return;
    QStringList items;
    for (const auto* deck : variantsByName_[static_cast<std::size_t>(nameIdx)]) {
        if (deck->variant.empty()) {
            items.append(QStringLiteral("%1 (default)").arg(qstr(deck->name)));
        } else {
            items.append(QStringLiteral("%1 (variante)").arg(qstr(deck->variant)));
        }
    }
    variant_->addItems(items);
    if (!items.isEmpty()) variant_->setCurrentIndex(0);
}

void GameDialog::onOk() {
    const std::string playedOn = utf8(date_->date().toString(QStringLiteral("yyyy-MM-dd")));
    const int nameIdx = deck_->currentIndex();
    if (nameIdx < 0 || nameIdx >= static_cast<int>(variantsByName_.size())) {
        showError(this, QStringLiteral("Please select a deck."), QStringLiteral("Validation Error"));
        return;
    }
    const int varIdx = variant_->currentIndex();
    if (varIdx < 0 ||
        varIdx >= static_cast<int>(variantsByName_[static_cast<std::size_t>(nameIdx)].size())) {
        showError(this, QStringLiteral("Please select a variante."),
                  QStringLiteral("Validation Error"));
        return;
    }
    const std::int64_t deckId =
        variantsByName_[static_cast<std::size_t>(nameIdx)][static_cast<std::size_t>(varIdx)]->id;

    const int oppIdx = opponentDeck_->currentIndex();
    if (oppIdx < 0 || oppIdx >= static_cast<int>(variantsByName_.size())) {
        showError(this, QStringLiteral("Please select an opponent deck."),
                  QStringLiteral("Validation Error"));
        return;
    }
    std::int64_t opponentDeckId = 0;
    for (const auto* deck : variantsByName_[static_cast<std::size_t>(oppIdx)]) {
        if (deck->variant.empty()) {
            opponentDeckId = deck->id;
            break;
        }
    }
    if (opponentDeckId == 0 && !variantsByName_[static_cast<std::size_t>(oppIdx)].empty()) {
        opponentDeckId = variantsByName_[static_cast<std::size_t>(oppIdx)][0]->id;
    }

    const auto entries = buildResultScoreEntries();
    const int resultIdx = result_->currentIndex();
    if (resultIdx < 0 || static_cast<std::size_t>(resultIdx) >= entries.size()) {
        showError(this, QStringLiteral("Please select a result."),
                  QStringLiteral("Validation Error"));
        return;
    }
    const int typeIdx = gameType_->currentIndex();
    if (typeIdx < 0 || static_cast<std::size_t>(typeIdx) >= gameTypes_.size()) {
        showError(this, QStringLiteral("Please select a game type."),
                  QStringLiteral("Validation Error"));
        return;
    }

    const std::string opponent = utf8(opponent_->text());
    const std::string notes = utf8(notes_->toPlainText());
    const auto result = entries[static_cast<std::size_t>(resultIdx)].result;
    const auto score = entries[static_cast<std::size_t>(resultIdx)].score;
    const auto gameTypeId = gameTypes_[static_cast<std::size_t>(typeIdx)].id;

    if (existing_) {
        auto saved = ctx_.games.update(existing_->id, playedOn, deckId, opponentDeckId, opponent,
                                       result, score, gameTypeId, notes);
        if (!saved) {
            showError(this, qstr(saved.error()));
            return;
        }
        saved_ = std::move(saved.value());
    } else {
        auto saved = ctx_.games.create(formatId_, playedOn, deckId, opponentDeckId, opponent,
                                       result, score, gameTypeId, notes, rotationId_);
        if (!saved) {
            showError(this, qstr(saved.error()));
            return;
        }
        saved_ = std::move(saved.value());
    }
    accept();
}

}  // namespace tracker::ui
