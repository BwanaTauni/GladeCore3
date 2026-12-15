// ui_drag.cpp — предмет под курсором при перетаскивании мышью.
#include <cstdio>

#include "palette.hpp"
#include "proc_shapes.hpp"
#include "ui.hpp"

namespace rnd {

using core::GameSession;

void drawDragItem(const UiState& ui, const GameSession& ses) {
  if (ui.dragKind == 0) return;
  std::string id;
  int count = 1;
  if (ui.dragKind == 1 && ui.dragIdx >= 0 && ui.dragIdx < ses.inv.size()) {
    const core::Slot& s = ses.inv.slots[static_cast<std::size_t>(ui.dragIdx)];
    id = s.id;
    count = s.count;
  } else if (ui.dragKind == 2 && ui.dragIdx >= 0 &&
             ui.dragIdx < core::EQ_COUNT) {
    id = ses.equip.slots[ui.dragIdx];
  }
  if (id.empty()) return;
  const core::ItemDef* def = ses.reg.item(id);
  int x = static_cast<int>(ui.mouseX) - 8;
  int y = static_cast<int>(ui.mouseY) - 8;
  gfx::rect(x - 2, y - 2, 20, 20, gfx::fade(pal::kUiBg, 0.75f));
  gfx::rectLine(x - 2, y - 2, 20, 20, 1, pal::kUiAccent);
  drawItemIcon(def ? def->shape : "log", x, y);
  if (count > 1 && ui.font) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%d", count);
    ui.font->drawShade(x + 12, y + 10, buf, pal::kUiText, pal::kInk);
  }
}

}  // namespace rnd end
