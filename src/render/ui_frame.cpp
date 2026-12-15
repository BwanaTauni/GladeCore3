// ui_frame.cpp — порядок отрисовки интерфейса поверх мира.
#include "ui_frame.hpp"

namespace rnd {

using core::GameSession;

void drawUi(const UiState& ui, const GameSession& ses) {
  drawHotbar(ui, ses);
  drawClock(ui, ses);
  drawDebug(ui, ses);
  if (ui.invOpen) drawInventory(ui, ses);
  if (ui.craftOpen) drawCraft(ui, ses);
  drawDragItem(ui, ses);
  drawHint(ui);
  drawMsg(ui);
}

}  // namespace rnd end
