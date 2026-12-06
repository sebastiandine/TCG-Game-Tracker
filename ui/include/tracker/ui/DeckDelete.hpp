#pragma once

#include "tracker/domain/Deck.hpp"

#include <cstdint>

class QWidget;

namespace tracker::ui {

struct AppContext;

[[nodiscard]] bool confirmAndDeleteDeckRow(QWidget* parent, AppContext& ctx,
                                           const Deck& deck);

}  // namespace tracker::ui
