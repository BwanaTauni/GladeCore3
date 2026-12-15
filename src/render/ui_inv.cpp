// ui_inv.cpp — окно инвентаря: рюкзак 8x3, кукла из 9 слотов, перетаскивание.
#include <cmath>
#include <cstdio>

#include "palette.hpp"
#include "proc_shapes.hpp"
#include "ui.hpp"

namespace rnd {

using core::EQ_COUNT;
using core::GameSession;
using gfx::RectF;

namespace {

void drawDollSilhouette() {
  // Силуэт куклы под слотами (едва заметный контур).
  int cx = 445;
  gfx::rect(cx - 8, 66, 16, 16, gfx::fade(pal::kUiBg, 0.5f));
  gfx::rect(cx - 10, 88, 20, 30, gfx::fade(pal::kUiBg, 0.5f));
  gfx::rect(cx - 9, 124, 18, 16, gfx::fade(pal::kUiBg, 0.5f));
  (void)cx;
}

void drawStatsColumn(const UiState& ui, const GameSession& ses) {
  if (!ui.font) return;
  core::Stats st = ses.stats();
  char buf[48];
  int x = 348;
  int y = 232;
  std::snprintf(buf, sizeof(buf), "УРОН %d", st.treeDamage);
  ui.font->draw(x, y, buf, pal::kUiText);
  std::snprintf(buf, sizeof(buf), "ИНТ %d", st.chopIntervalMs);
  ui.font->draw(x + 64, y, buf, pal::kUiText);
  std::snprintf(buf, sizeof(buf), "СКОР %.1f", st.moveSpeed);
  ui.font->draw(x + 128, y, buf, pal::kUiText);
}

void drawBagGrid(const UiState& ui, const GameSession& ses) {
  int bagN = ses.tun.bagSlots();
  for (int i = 0; i < bagN; ++i) {
    RectF r = bagSlotRect(i);
    drawSlotBox(r, i == ui.hoverInv, false);
    if (i < ses.inv.size()) {
      const core::Slot& s = ses.inv.slots[static_cast<std::size_t>(i)];
      bool dragging = (ui.dragKind == 1 && ui.dragIdx == i);
      if (!dragging) drawItemInSlot(ses, s.id, s.count, r, ui.font);
    }
  }
  if (ui.font) ui.font->draw(96, 108, "РЮКЗАК", pal::kUiDim);
}

void drawDollSlots(const UiState& ui, const GameSession& ses) {
  for (int es = 0; es < EQ_COUNT; ++es) {
    RectF r = dollSlotRect(es);
    bool hover = (es == ui.hoverDoll);
    drawSlotBox(r, hover, false);
    const std::string& id = ses.equip.slots[es];
    bool dragging = (ui.dragKind == 2 && ui.dragIdx == es);
    if (!dragging) drawItemInSlot(ses, id, id.empty() ? 0 : 1, r, ui.font);
    if (ui.font && id.empty()) {
      const core::SlotDef* sd = ses.reg.slot(core::equipSlotId(es));
      if (sd) {
        // Первая буква названия слота — бледная подсказка в пустой ячейке.
        std::size_t cut = (sd->name.size() > 1 &&
                           static_cast<unsigned char>(sd->name[0]) >= 0xC0)
                              ? 2
                              : 1;
        std::string first = sd->name.substr(0, cut);
        ui.font->draw(static_cast<int>(r.x) + 7, static_cast<int>(r.y) + 7,
                      first, gfx::fade(pal::kUiDim, 0.6f));
      }
    }
  }
  if (ui.font) {
    ui.font->draw(366, 64, "КУКЛА", pal::kUiDim);
    const core::SlotDef* sd = ui.hoverDoll >= 0
                                  ? ses.reg.slot(core::equipSlotId(ui.hoverDoll))
                                  : nullptr;
    if (sd) ui.font->draw(366, 240, sd->name, pal::kUiAccent);
  }
}

void drawTooltip(const UiState& ui, const GameSession& ses) {
  if (!ui.font) return;
  const std::string* id = nullptr;
  if (ui.hoverInv >= 0 && ui.hoverInv < ses.inv.size()) {
    const core::Slot& s = ses.inv.slots[static_cast<std::size_t>(ui.hoverInv)];
    if (!s.empty()) id = &s.id;
  }
  if (!id && ui.hoverDoll >= 0) {
    const std::string& e = ses.equip.slots[ui.hoverDoll];
    if (!e.empty()) id = &e;
  }
  if (!id) return;
  const core::ItemDef* def = ses.reg.item(*id);
  if (!def) return;
  std::string line = def->name;
  int w = ui.font->width(line);
  RectF r{static_cast<float>(640 - w - 16), 326.f, static_cast<float>(w + 10),
          14.f};
  drawPanel(r, pal::kUiBg);
  ui.font->draw(static_cast<int>(r.x) + 5, 330, line, pal::kUiText);
}

}  // namespace

void drawInventory(const UiState& ui, const GameSession& ses) {
  if (!ui.invOpen) return;
  RectF p = invPanelRect();
  drawPanel(p, pal::kUiBg);
  if (ui.font) {
    ui.font->draw(92, 50, "СНАРЯЖЕНИЕ И РЮКЗАК", pal::kUiAccent);
    ui.font->draw(92, 356 - 22, "I — ЗАКРЫТЬ", gfx::fade(pal::kUiDim, 0.8f));
  }
  drawBagGrid(ui, ses);
  if (!ui.craftOpen) {
    drawDollSilhouette();
    drawDollSlots(ui, ses);
    drawStatsColumn(ui, ses);
  }
  drawTooltip(ui, ses);
}

}  // namespace rnd end
