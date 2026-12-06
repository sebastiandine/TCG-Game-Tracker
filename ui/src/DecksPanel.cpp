#include "tracker/ui/DecksPanel.hpp"

#include "tracker/domain/DeckGroup.hpp"
#include "tracker/ui/AppContext.hpp"
#include "tracker/ui/DeckDelete.hpp"
#include "tracker/ui/EditDeckDialog.hpp"
#include "tracker/ui/RenameDeckDialog.hpp"
#include "tracker/ui/UiText.hpp"

#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QTextEdit>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace tracker::ui {
namespace {

constexpr int kKindRole = Qt::UserRole;
constexpr int kIdRole = Qt::UserRole + 1;
constexpr int kNameRole = Qt::UserRole + 2;
constexpr int kKindDeck = 1;
constexpr int kKindGroup = 2;

QString deckItemLabel(const Deck& deck) {
    if (deck.variant.empty()) return qstr(deck.name);
    return QStringLiteral("%1 / Variante: %2").arg(qstr(deck.name), qstr(deck.variant));
}

}  // namespace

DecksPanel::DecksPanel(QWidget* parent, AppContext& ctx) : QWidget(parent), ctx_(ctx) {
    auto* root = new QVBoxLayout(this);
    auto* box = new QGroupBox(QStringLiteral("New Deck"), this);
    auto* form = new QFormLayout(box);
    name_ = new QLineEdit(box);
    archetype_ = new QComboBox(box);
    variant_ = new QLineEdit(box);
    note_ = new QTextEdit(box);
    note_->setFixedHeight(52);
    form->addRow(QStringLiteral("Name:"), name_);
    form->addRow(QStringLiteral("Archetype:"), archetype_);
    form->addRow(QStringLiteral("Variante:"), variant_);
    form->addRow(QStringLiteral("Variante Note:"), note_);
    auto* add = new QPushButton(QStringLiteral("Add Deck"), box);
    auto* addRow = new QHBoxLayout;
    addRow->addStretch(1);
    addRow->addWidget(add);
    form->addRow(addRow);
    root->addWidget(box);

    tree_ = new QTreeWidget(this);
    tree_->setHeaderHidden(true);
    tree_->setIndentation(18);
    tree_->setContextMenuPolicy(Qt::CustomContextMenu);
    root->addWidget(tree_, 1);

    connect(add, &QPushButton::clicked, this, [this] { onAdd(); });
    connect(tree_, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem* item, int) {
        if (item == nullptr || item->data(0, kKindRole).toInt() != kKindDeck) return;
        if (const Deck* deck = deckById(item->data(0, kIdRole).toLongLong())) onEdit(*deck);
    });
    connect(tree_, &QTreeWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
        auto* item = tree_->itemAt(pos);
        if (item == nullptr) return;
        tree_->setCurrentItem(item);
        QMenu menu(this);
        if (item->data(0, kKindRole).toInt() == kKindDeck) {
            const Deck* deck = deckById(item->data(0, kIdRole).toLongLong());
            if (deck == nullptr) return;
            const Deck copy = *deck;
            menu.addAction(QStringLiteral("Edit"), this, [this, copy] { onEdit(copy); });
            menu.addAction(copy.variant.empty() ? QStringLiteral("Delete deck")
                                                : QStringLiteral("Delete variante"),
                           this, [this, copy] { onDelete(copy); });
        } else if (item->data(0, kKindRole).toInt() == kKindGroup) {
            const std::string name = utf8(item->data(0, kNameRole).toString());
            menu.addAction(QStringLiteral("Rename deck"), this,
                           [this, name] { onRenameGroup(name); });
        } else {
            return;
        }
        menu.exec(tree_->viewport()->mapToGlobal(pos));
    });
    connect(tree_, &QTreeWidget::itemEntered, this, [this](QTreeWidgetItem* item, int) {
        if (item != nullptr && item->data(0, kKindRole).toInt() == kKindDeck) {
            if (const Deck* deck = deckById(item->data(0, kIdRole).toLongLong())) {
                tree_->setToolTip(deck->variantNote.empty() ? QString() : qstr(deck->variantNote));
                return;
            }
        }
        tree_->setToolTip(QString());
    });
    tree_->setMouseTracking(true);
}

const Deck* DecksPanel::deckById(std::int64_t id) const {
    for (const auto& deck : decks_) {
        if (deck.id == id) return &deck;
    }
    return nullptr;
}

void DecksPanel::onAdd() {
    if (formatId_ <= 0) return;
    if (archetypes_.empty()) {
        showInfo(this, QStringLiteral("Please add at least one archetype first."),
                 QStringLiteral("No Archetypes"));
        return;
    }
    const int archSel = archetype_->currentIndex();
    if (archSel < 0 || static_cast<std::size_t>(archSel) >= archetypes_.size()) {
        showError(this, QStringLiteral("Please select an archetype."),
                  QStringLiteral("Validation Error"));
        return;
    }
    auto result = ctx_.decks.create(formatId_, archetypes_[static_cast<std::size_t>(archSel)].id,
                                    utf8(name_->text()), utf8(variant_->text()),
                                    utf8(note_->toPlainText()), rotationId_);
    if (!result) {
        showError(this, qstr(result.error()));
        return;
    }
    name_->clear();
    variant_->clear();
    note_->clear();
    refreshTree();
}

void DecksPanel::onEdit(const Deck& deck) {
    EditDeckDialog dialog(this, ctx_, deck, archetypes_);
    if (dialog.exec() == QDialog::Accepted) refreshTree();
}

void DecksPanel::onDelete(const Deck& deck) {
    if (confirmAndDeleteDeckRow(this, ctx_, deck)) refreshTree();
}

void DecksPanel::onRenameGroup(const std::string& name) {
    RenameDeckDialog dialog(this, ctx_.decks, formatId_, rotationId_, name);
    if (dialog.exec() == QDialog::Accepted) refreshTree();
}

void DecksPanel::fillArchetypeChoice() {
    const int previous = archetype_->currentIndex();
    archetype_->clear();
    archetypes_.clear();
    auto listed = ctx_.decks.listByGame(ctx_.config.current().selectedGameId);
    if (!listed) return;
    archetypes_ = std::move(listed.value());
    QStringList names;
    for (const auto& archetype : archetypes_) names.append(qstr(archetype.name));
    archetype_->addItems(names);
    if (!archetypes_.empty()) {
        if (previous >= 0 && static_cast<std::size_t>(previous) < archetypes_.size()) {
            archetype_->setCurrentIndex(previous);
        } else {
            archetype_->setCurrentIndex(0);
        }
    }
}

void DecksPanel::loadFormat(std::int64_t formatId, std::int64_t rotationId) {
    formatId_ = formatId;
    rotationId_ = rotationId;
    fillArchetypeChoice();
    refreshTree();
}

void DecksPanel::refreshTree() {
    tree_->clear();
    decks_.clear();
    if (formatId_ <= 0) return;
    auto result = ctx_.decks.listByFormat(formatId_, rotationId_);
    if (!result) return;
    decks_ = result.value();
    const auto groups = groupDecksByName(decks_);
    for (const auto& group : groups) {
        const bool hasSubdecks = group.variants.size() > 1;
        QTreeWidgetItem* parent = tree_->invisibleRootItem();
        if (hasSubdecks) {
            parent = new QTreeWidgetItem(tree_);
            parent->setText(0, QStringLiteral("%1 (%2)")
                                   .arg(qstr(group.name))
                                   .arg(group.variants.size()));
            parent->setData(0, kKindRole, kKindGroup);
            parent->setData(0, kNameRole, qstr(group.name));
        }
        for (const auto& deck : group.variants) {
            auto* item = new QTreeWidgetItem(parent);
            item->setText(0, deckItemLabel(deck));
            item->setData(0, kKindRole, kKindDeck);
            item->setData(0, kIdRole, static_cast<qlonglong>(deck.id));
            if (!deck.variantNote.empty()) item->setToolTip(0, qstr(deck.variantNote));
        }
        if (hasSubdecks) parent->setExpanded(true);
    }
}

void DecksPanel::applyTheme() {}

}  // namespace tracker::ui
