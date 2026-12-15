// world_actors.cpp — отрисовка игрока (вид 3/4), предмета в руках и замаха.
#include <cmath>

#include "palette.hpp"
#include "proc_shapes.hpp"
#include "world_draw.hpp"

namespace rnd {

using core::Vec2;
using gfx::Col;

namespace {

void drawLegs(int bx, int by, float phase, Vec2 facing, bool moving) {
  int swingL = 0;
  int swingR = 0;
  if (moving) {
    swingL = static_cast<int>(std::sin(phase) * 2.f);
    swingR = -swingL;
  }
  bool flip = facing.x < -0.35f;
  if (!flip) {
    gfx::rect(bx - 3, by - 5 + swingL, 3, 5, pal::kWood1);
    gfx::rect(bx + 1, by - 5 + swingR, 3, 5, pal::kWood2);
    gfx::rect(bx - 3, by - 1 + swingL, 3, 1, pal::kWood0);
    gfx::rect(bx + 1, by - 1 + swingR, 3, 1, pal::kWood0);
  } else {
    gfx::rect(bx - 3, by - 5 + swingR, 3, 5, pal::kWood2);
    gfx::rect(bx + 1, by - 5 + swingL, 3, 5, pal::kWood1);
    gfx::rect(bx - 3, by - 1 + swingR, 3, 1, pal::kWood0);
    gfx::rect(bx + 1, by - 1 + swingL, 3, 1, pal::kWood0);
  }
}

void drawTorso(int bx, int by, const core::Equipment& eq, bool armor) {
  gfx::rect(bx - 4, by - 13, 8, 8, armor ? pal::kWood3 : pal::kCloth1);
  gfx::rect(bx - 4, by - 13, 2, 8, armor ? pal::kWood4 : pal::kCloth2);
  gfx::rect(bx + 2, by - 13, 2, 8, armor ? pal::kWood1 : pal::kCloth0);
  gfx::rect(bx - 4, by - 6, 8, 1, pal::kWood0);
  if (!eq.slots[core::EQ_CHEST].empty()) {
    gfx::rect(bx - 3, by - 11, 6, 2, pal::kWood5);
    gfx::px(bx, by - 10, pal::kWood1);
  }
  if (!eq.slots[core::EQ_AMULET].empty()) {
    gfx::px(bx - 1, by - 9, pal::kAmber1);
    gfx::px(bx + 1, by - 9, pal::kAmber1);
    gfx::px(bx, by - 8, pal::kAmber0);
  }
}

void drawHead(int bx, int by, Vec2 facing, bool helmet) {
  gfx::rect(bx - 3, by - 20, 6, 6, pal::kSkin2);
  gfx::rect(bx - 3, by - 20, 1, 6, pal::kSkin1);
  gfx::rect(bx + 2, by - 20, 1, 6, pal::kSkin1);
  gfx::rect(bx - 3, by - 21, 6, 2, pal::kHair2);
  gfx::rect(bx - 4, by - 21, 2, 1, pal::kHair2);
  gfx::rect(bx + 2, by - 21, 2, 1, pal::kHair2);
  int ey = by - 17;
  if (facing.y > 0.35f) {
    gfx::px(bx - 2, ey, pal::kInk);
    gfx::px(bx + 1, ey, pal::kInk);
  } else if (facing.x > 0.35f) {
    gfx::px(bx + 1, ey, pal::kInk);
    gfx::px(bx + 2, ey, pal::kInk);
  } else if (facing.x < -0.35f) {
    gfx::px(bx - 2, ey, pal::kInk);
    gfx::px(bx - 1, ey, pal::kInk);
  } else {
    gfx::px(bx - 2, ey, pal::kSkin0);
    gfx::px(bx + 1, ey, pal::kSkin0);
  }
  if (helmet) {
    gfx::rect(bx - 4, by - 22, 8, 3, pal::kWood3);
    gfx::rect(bx - 4, by - 22, 8, 1, pal::kWood5);
    gfx::rect(bx - 4, by - 20, 8, 1, pal::kWood1);
    gfx::rect(bx - 1, by - 23, 2, 1, pal::kWood4);
  }
}

void drawHands(int bx, int by, const core::Equipment& eq, bool gloves) {
  bool l = !eq.slots[core::EQ_HAND_L].empty();
  bool r = !eq.slots[core::EQ_HAND_R].empty();
  Col c = gloves ? pal::kLinen1 : pal::kSkin2;
  Col cs = gloves ? pal::kLinen0 : pal::kSkin1;
  gfx::rect(bx - 6, by - 11, 2, 4, l ? c : pal::kSkin2);
  gfx::px(bx - 6, by - 8, cs);
  gfx::rect(bx + 4, by - 11, 2, 4, r ? c : pal::kSkin2);
  gfx::px(bx + 5, by - 8, cs);
}

void drawTool(const DrawCtx& c, int bx, int by, const core::Equipment& eq,
              Vec2 facing) {
  std::string tool = eq.toolInHands();
  if (tool.empty() || tool == "bare_hands") return;
  const core::ItemDef* def = c.ses->reg.item(tool);
  if (!def || def->shape != "axe") return;
  float ang = -1.2f;
  if (facing.x > 0.35f) ang = -0.35f;
  else if (facing.x < -0.35f) ang = -2.8f;
  else if (facing.y > 0.35f) ang = 0.25f;
  float sw = c.ses->player.swingT / (c.ses->player.swingDur > 1.f
                                         ? c.ses->player.swingDur
                                         : 260.f);
  if (c.ses->player.swinging) ang += -1.4f + 2.8f * sw;
  int hx = bx + (facing.x < -0.2f ? -6 : 6);
  int hy = by - 10;
  int len = 9;
  int tx = hx + static_cast<int>(std::cos(ang) * static_cast<float>(len));
  int ty = hy + static_cast<int>(std::sin(ang) * static_cast<float>(len));
  gfx::line(hx, hy, tx, ty, 2, pal::kWood3);
  gfx::line(hx, hy - 1, tx, ty - 1, 1, pal::kWood5);
  int bl = 4;
  gfx::rect(tx - bl / 2, ty - 2, bl, 4, pal::kSoil4);
  gfx::px(tx, ty - 2, pal::kLinen1);
  gfx::px(tx + 1, ty + 1, pal::kSoil3);
}

}  // namespace

void drawPlayer(const DrawCtx& c) {
  const core::Player& pl = c.ses->player;
  const core::Equipment& eq = c.ses->equip;
  Vec2 s = c.cam->toScreen(pl.pos);
  int bx = static_cast<int>(std::round(s.x));
  int by = static_cast<int>(std::round(s.y));
  bool moving = pl.moved > 0.01f;
  drawShadowEllipse(bx, by + 1, 7, 4, pal::kSoil0, 0.6f);
  if (moving) {
    float f = std::fmod(pl.walkPhase * 0.5f, 1.f);
    gfx::ellipse(bx, by + 1, 5 + static_cast<int>(f * 3.f), 2,
                 gfx::fade(pal::kSoil3, 0.25f * (1.f - f)));
  }
  if (pl.hitFlash > 0.f)
    gfx::ellipse(bx, by - 2, 8, 3, gfx::fade(pal::kUiGood, pl.hitFlash));
  drawLegs(bx, by, pl.walkPhase, pl.facing, moving);
  if (!eq.slots[core::EQ_FEET].empty()) {
    gfx::rect(bx - 3, by - 5, 3, 5, pal::kWood2);
    gfx::rect(bx + 1, by - 5, 3, 5, pal::kWood3);
    gfx::rect(bx - 3, by - 1, 3, 1, pal::kWood0);
    gfx::rect(bx + 1, by - 1, 3, 1, pal::kWood0);
  }
  drawTorso(bx, by, eq, !eq.slots[core::EQ_CHEST].empty());
  drawHands(bx, by, eq, !eq.slots[core::EQ_GLOVES].empty());
  drawHead(bx, by, pl.facing, !eq.slots[core::EQ_HEAD].empty());
  drawTool(c, bx, by, eq, pl.facing);
  if (pl.swinging) {
    float k = pl.swingT / (pl.swingDur > 1.f ? pl.swingDur : 260.f);
    if (k > 0.25f && k < 0.75f) {
      float a = -1.2f + 2.8f * k + (pl.facing.x < 0.f ? -1.6f : 0.f);
      int ax = bx + static_cast<int>(std::cos(a) * 13.f);
      int ay = by - 8 + static_cast<int>(std::sin(a) * 13.f);
      gfx::px(ax, ay, gfx::fade(pal::kUiText, 0.9f));
      gfx::px(ax + 1, ay, gfx::fade(pal::kUiText, 0.5f));
    }
  }
}

}  // namespace rnd end
