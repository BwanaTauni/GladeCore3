#pragma once
// ui_frame.hpp — общий кадр интерфейса: HUD, окна, перетаскивание.
#include "../core/session.hpp"
#include "ui.hpp"

namespace rnd {

void drawUi(const UiState& ui, const core::GameSession& ses);

}  // namespace rnd // end
