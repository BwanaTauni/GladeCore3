// ui_panel.cpp — геометрия окон интерфейса и общие виджеты (панель, ячейка).
#include <cmath>

#include "palette.hpp"
#include "proc_shapes.hpp"
#include "ui.hpp"

namespace rnd {

using core::GameSession;
using gfx::Col;
using gfx::RectF;

bool pointIn(RectF r, float x, float y) {
  return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h;
}

RectF hotbarSlotRect(int i) {
  int total = 9 * kSlotPx + 8 * kBagGap;
  float x0 = static_cast<float>((640 - total) / 2);
  return RectF{x0 + static_cast<float>(i * (kSlotPx + kBagGap)),
               338.f, static_cast<float>(kSlotPx), static_cast<float>(kSlotPx)};
}

RectF bagSlotRect(int i) {
  int col = i % 8;
  int row = i / 8;
  return RectF{96.f + static_cast<float>(col * (kBagSlotPx + kBagGap)),
               118.f + static_cast<float>(row * (kBagSlotPx + kBagGap)),
               static_cast<float>(kBagSlotPx), static_cast<float>(kBagSlotPx)};
}

// Кукла: 3x3 — руки по бокам шлема, кольца по бокам брони, низ — перчатки/обувь/амулет.
RectF dollSlotRect(int slot) {
  static const int kCol[core::EQ_COUNT] = {1, 1, 0, 1, 0, 2, 2, 0, 2};
  static const int kRow[core::EQ_COUNT] = {0, 1, 2, 2, 1, 1, 2, 0, 0};
  if (slot < 0 || slot >= core::EQ_COUNT) return RectF{};
  float x = 366.f + static_cast<float>(kCol[slot] * 44);
  float y = 74.f + static_cast<float>(kRow[slot] * 36);
  return RectF{x, y, static_cast<float>(kBagSlotPx), static_cast<float>(kBagSlotPx)};
}

RectF craftRowRect(int r) {
  return RectF{176.f, 96.f + static_cast<float>(r * 34), 300.f, 30.f};
}

RectF invPanelRect() { return RectF{78.f, 40.f, 484.f, 282.f}; }
RectF craftPanelRect() { return RectF{160.f, 64.f, 320.f, 232.f}; }
RectF dollPanelRect() { return RectF{346.f, 56.f, 200.f, 170.f}; }

}  // namespace rnd end
