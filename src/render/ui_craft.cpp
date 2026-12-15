// ui_craft.cpp — окно крафта у верстака: список рецептов, стоимость, нехватка.
#include <cmath>
#include <cstdio>

#include "palette.hpp"
#include "proc_shapes.hpp"
#include "ui.hpp"

namespace rnd {

using core::GameSession;
using core::RecipeDef;
using gfx::RectF;

namespace {

bool canMake(const GameSession& ses, const RecipeDef& r) {
  for (const auto& c : r.needs)
    if (ses.inv.count(c.id) < c.count) return false;
  return true;
}

void drawRecipeRow(const UiState& ui, const GameSession& ses, int i,
                   const RecipeDef& r) {
  RectF row = craftRowRect(i);
  bool ok = canMake(ses, r);
  bool hot = (i == ui.hoverRecipe);
  gfx::rectF(row, hot ? pal::kUiFrame : pal::kUiBg);
  gfx::rectLine(static_cast<int>(row.x), static_cast<int>(row.y),
                static_cast<int>(row.w), static_cast<int>(row.h), 1,
                ok ? pal::kUiAccent : pal::kUiFrame);
  const core::ItemDef* def = ses.reg.item(r.outId);
  drawItemIcon(def ? def->shape : "log", static_cast<int>(row.x) + 6,
               static_cast<int>(row.y) + 7);
  if (!ui.font) return;
  ui.font->draw(static_cast<int>(row.x) + 28, static_cast<int>(row.y) + 4,
                def ? def->name : r.outId, ok ? pal::kUiText : pal::kUiDim);
  int x = static_cast<int>(row.x) + 28;
  int y = static_cast<int>(row.y) + 15;
  for (const auto& c : r.needs) {
    const core::ItemDef* nd = ses.reg.item(c.id);
    std::string nm = nd ? nd->name : c.id;
    char buf[64];
    int have = ses.inv.count(c.id);
    std::snprintf(buf, sizeof(buf), "%s %d/%d", nm.c_str(), have, c.count);
    gfx::Col col = have >= c.count ? pal::kUiGood : pal::kUiBad;
    ui.font->draw(x, y, buf, col);
    x += ui.font->width(buf) + 8;
  }
}

void drawCraftFooter(const UiState& ui, const GameSession& ses,
                     const RecipeDef* hot) {
  if (!ui.font) return;
  std::string line;
  if (hot) {
    if (canMake(ses, *hot))
      line = "E ИЛИ КЛИК — СОЗДАТЬ";
    else
      line = "НЕ ХВАТАЕТ МАТЕРИАЛОВ";
  } else {
    line = "БРОСЬТЕ ПРЕДМЕТ, ЧТОБЫ НАДЕТЬ";
  }
  RectF row = craftPanelRect();
  ui.font->draw(static_cast<int>(row.x) + 16, static_cast<int>(row.y) + 202,
                line, hot && canMake(ses, *hot) ? pal::kUiGood : pal::kUiDim);
}

}  // namespace

void drawCraft(const UiState& ui, const GameSession& ses) {
  if (!ui.craftOpen) return;
  RectF p = craftPanelRect();
  drawPanel(p, pal::kUiBg);
  if (ui.font) ui.font->draw(static_cast<int>(p.x) + 16,
                             static_cast<int>(p.y) + 8, "ВЕРСТАК", pal::kUiAccent);
  const RecipeDef* hot = nullptr;
  int n = static_cast<int>(ses.reg.recipes.size());
  for (int i = 0; i < n; ++i) {
    const RecipeDef& r = ses.reg.recipes[static_cast<std::size_t>(i)];
    drawRecipeRow(ui, ses, i, r);
    if (i == ui.hoverRecipe) hot = &r;
  }
  drawCraftFooter(ui, ses, hot);
  if (ui.font)
    ui.font->draw(static_cast<int>(p.x) + 16, static_cast<int>(p.y) + 214,
                  "B — ЗАКРЫТЬ", gfx::fade(pal::kUiDim, 0.8f));
}

}  // namespace rnd end
