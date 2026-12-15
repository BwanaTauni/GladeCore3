#pragma once
// ui.hpp — интерфейс GladeCore: геометрия окон, HUD, инвентарь с куклой, крафт.
#include <string>

#include "../core/session.hpp"
#include "font.hpp"
#include "gfx.hpp"

namespace core {
struct GameSession;
}

namespace rnd {

// Состояние интерфейса: что открыто, что тащат мышью, что под курсором.
struct UiState {
  const BitmapFont* font = nullptr;
  float time = 0.f;
  bool invOpen = false;
  bool craftOpen = false;
  bool debug = false;
  int dragKind = 0;      // 0 — не тащим, 1 — ячейка рюкзака, 2 — слот куклы
  int dragIdx = -1;
  int hoverInv = -1;     // ячейка рюкзака под курсором
  int hoverDoll = -1;    // слот куклы под курсором
  int hoverHot = -1;     // ячейка хотбара под курсором
  int hoverRecipe = -1;  // строка рецепта под курсором
  float mouseX = 320.f;
  float mouseY = 180.f;
  std::string hint;      // подсказка вверху экрана
  std::string msg;       // всплывающее сообщение внизу
  float msgT = 0.f;      // секунд до исчезновения
};

constexpr int kSlotPx = 20;      // ячейка хотбара
constexpr int kBagSlotPx = 22;   // ячейка рюкзака и куклы
constexpr int kBagGap = 2;

gfx::RectF hotbarSlotRect(int i);
gfx::RectF bagSlotRect(int i);
gfx::RectF dollSlotRect(int slot);
gfx::RectF craftRowRect(int r);
gfx::RectF invPanelRect();
gfx::RectF craftPanelRect();
gfx::RectF dollPanelRect();

bool pointIn(gfx::RectF r, float x, float y);
void drawPanel(gfx::RectF r, gfx::Col tint);
void drawSlotBox(gfx::RectF r, bool hover, bool selected);
void drawItemInSlot(const core::GameSession& ses, const std::string& id,
                    int count, gfx::RectF r, const BitmapFont* font);

void drawHotbar(const UiState& ui, const core::GameSession& ses);
void drawClock(const UiState& ui, const core::GameSession& ses);
void drawHint(const UiState& ui);
void drawMsg(const UiState& ui);
void drawDebug(const UiState& ui, const core::GameSession& ses);
void drawInventory(const UiState& ui, const core::GameSession& ses);
void drawCraft(const UiState& ui, const core::GameSession& ses);
void drawDragItem(const UiState& ui, const core::GameSession& ses);

}  // namespace rnd // end
