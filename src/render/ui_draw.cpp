// ui_draw.cpp — виджеты интерфейса: HUD (хотбар, часы), подсказка, сообщение, отладка.
#include <cmath>
#include <cstdio>

#include "palette.hpp"
#include "proc_shapes.hpp"
#include "sky.hpp"
#include "ui.hpp"

namespace rnd {

using core::GameSession;
using gfx::Col;
using gfx::RectF;

void drawPanel(RectF r, Col tint) {
  gfx::rectF(r, gfx::fade(pal::kUiShade, 0.55f));
  gfx::rectF(RectF{r.x + 1.f, r.y + 1.f, r.w, r.h}, pal::kUiBg);
  gfx::rectLine(static_cast<int>(r.x + 1.f), static_cast<int>(r.y + 1.f),
                static_cast<int>(r.w), static_cast<int>(r.h), 1, pal::kUiFrame);
  gfx::rectLine(static_cast<int>(r.x + 3.f), static_cast<int>(r.y + 3.f),
                static_cast<int>(r.w - 4.f), static_cast<int>(r.h - 4.f), 1,
                gfx::fade(pal::kInk, 0.6f));
  (void)tint;
}

void drawSlotBox(RectF r, bool hover, bool selected) {
  gfx::rectF(r, pal::kUiBg);
  gfx::rectLine(static_cast<int>(r.x), static_cast<int>(r.y),
                static_cast<int>(r.w), static_cast<int>(r.h), 1,
                hover ? pal::kUiAccent : pal::kUiFrame);
  if (selected) {
    gfx::rectLine(static_cast<int>(r.x) + 1, static_cast<int>(r.y) + 1,
                  static_cast<int>(r.w) - 2, static_cast<int>(r.h) - 2, 1,
                  pal::kUiAccent);
  }
}

void drawItemInSlot(const GameSession& ses, const std::string& id, int count,
                    RectF r, const BitmapFont* font) {
  if (id.empty() || count <= 0) return;
  const core::ItemDef* def = ses.reg.item(id);
  std::string shape = def ? def->shape : "fists";
  int ix = static_cast<int>(r.x + (r.w - 16.f) * 0.5f);
  int iy = static_cast<int>(r.y + (r.h - 16.f) * 0.5f);
  drawItemIcon(shape, ix, iy);
  if (count > 1 && font) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%d", count);
    int tw = font->width(buf);
    font->drawShade(static_cast<int>(r.x + r.w) - tw - 3,
                    static_cast<int>(r.y + r.h) - 10, buf, pal::kUiText,
                    pal::kInk);
  }
}

void drawHotbar(const UiState& ui, const GameSession& ses) {
  int hot = ses.tun.hotbar;
  int base = ses.inv.size() - hot;
  for (int i = 0; i < hot; ++i) {
    RectF r = hotbarSlotRect(i);
    bool sel = (i == ses.inv.selected);
    drawSlotBox(r, i == ui.hoverHot, sel);
    int idx = base + i;
    if (idx >= 0 && idx < ses.inv.size()) {
      const core::Slot& s = ses.inv.slots[static_cast<std::size_t>(idx)];
      drawItemInSlot(ses, s.id, s.count, r, ui.font);
    }
    if (ui.font) {
      char num[4] = {static_cast<char>('0' + i + 1), 0, 0, 0};
      ui.font->draw(static_cast<int>(r.x) + 2, static_cast<int>(r.y) + 1, num,
                    gfx::fade(pal::kUiDim, 0.9f));
    }
  }
}

void drawClock(const UiState& ui, const GameSession& ses) {
  if (!ui.font) return;
  char buf[40];
  ses.clockText(buf, sizeof(buf));
  RectF r{448.f, 4.f, 188.f, 20.f};
  drawPanel(r, pal::kUiBg);
  drawSkyIcon(ses.hourOfDay(), 452, 6);
  ui.font->draw(472, 11, buf, pal::kUiText);
}

void drawHint(const UiState& ui) {
  if (!ui.font || ui.hint.empty()) return;
  int w = ui.font->width(ui.hint);
  RectF r{static_cast<float>((640 - w) / 2 - 8), 28.f,
          static_cast<float>(w + 16), 16.f};
  drawPanel(r, pal::kUiBg);
  ui.font->draw(static_cast<int>(r.x) + 8, 33, ui.hint, pal::kUiText);
}

void drawMsg(const UiState& ui) {
  if (!ui.font || ui.msg.empty() || ui.msgT <= 0.f) return;
  int w = ui.font->width(ui.msg);
  int x = (640 - w) / 2;
  float a = core::clampf(ui.msgT / 0.5f, 0.f, 1.f);
  ui.font->drawShade(x, 298, ui.msg, gfx::fade(pal::kUiText, a), pal::kInk);
}

void drawDebug(const UiState& ui, const GameSession& ses) {
  if (!ui.font || !ui.debug) return;
  char buf[96];
  std::snprintf(buf, sizeof(buf), "X%.0f Y%.0f ТИК %d", ses.player.pos.x,
                ses.player.pos.y, ses.tickNo);
  ui.font->drawShade(6, 6, buf, pal::kUiGood, pal::kInk);
  std::snprintf(buf, sizeof(buf), "ОБЪЕКТОВ %d  ЧАСТИЦ %d",
                static_cast<int>(ses.world.entities.size()), 0);
  ui.font->drawShade(6, 16, buf, pal::kUiGood, pal::kInk);
}

}  // namespace rnd end
