// world_objects.cpp — рисование деревьев, пней, верстака, дропов и призрака.
#include <cmath>

#include "palette.hpp"
#include "proc_shapes.hpp"
#include "world_draw.hpp"

namespace rnd {

using core::EntState;
using core::ObjType;
using core::Vec2;
using gfx::Col;

namespace {

Col leafTone(int k) {
  if (k < 0) k = 0;
  if (k > 5) k = 5;
  return pal::kLeaf[k];
}

int treeSeed(const core::Entity& e) { return e.id * 17 + 3; }

void drawTrunk(int bx, int by, float rotRad, const core::Entity& e) {
  int h = 22;
  int tw = 7;
  if (std::fabs(rotRad) < 0.01f) {
    gfx::rect(bx - tw / 2, by - h, tw, h, pal::kWood2);
    gfx::rect(bx - tw / 2, by - h, 2, h, pal::kWood4);
    gfx::rect(bx + tw / 2 - 2, by - h, 2, h, pal::kWood1);
    gfx::rect(bx - tw / 2, by - 2, tw, 2, pal::kWood1);
    for (int i = 0; i < 4; ++i) {
      int y = by - 5 - i * 5;
      if (hash01(bx, y, treeSeed(e)) > 0.5f)
        gfx::px(bx - 1 + (i % 3), y, pal::kWood0);
    }
  } else {
    // Падающий ствол: поворачиваем сегменты вокруг основания.
    int segs = 11;
    for (int i = 0; i < segs; ++i) {
      float t = static_cast<float>(i) / static_cast<float>(segs - 1);
      float sx = std::sin(rotRad) * 22.f * t;
      float sy = -std::cos(rotRad) * 22.f * t;
      int px = bx + static_cast<int>(sx);
      int py = by + static_cast<int>(sy);
      gfx::rect(px - 3, py - 2, 7, 4, i % 2 == 0 ? pal::kWood2 : pal::kWood3);
      gfx::rect(px - 3, py - 2, 1, 4, pal::kWood4);
      gfx::rect(px + 2, py - 2, 2, 4, pal::kWood1);
    }
  }
}

void drawCrown(int cx, int cy, int r, const core::Entity& e, float tilt,
               float shakeK) {
  int seed = treeSeed(e);
  int ox = static_cast<int>(tilt * 10.f);
  int oy = static_cast<int>(shakeK * 1.5f);
  drawBlob(cx + ox, cy + oy, r, pal::kLeaf2, seed, true);
  drawBlob(cx + ox - r / 3, cy + oy - r / 4, r * 3 / 5, pal::kLeaf3, seed + 1, true);
  drawBlob(cx + ox + r / 3, cy + oy - r / 3, r / 2, pal::kLeaf4, seed + 2, true);
  drawBlob(cx + ox - r / 4, cy + oy - r / 2, r / 3, pal::kLeaf5, seed + 3, true);
  drawBlob(cx + ox + r / 5, cy + oy + r / 3, r / 2, pal::kLeaf1, seed + 4, true);
  for (int i = 0; i < 7; ++i) {
    float hx = hash01(cx, cy, seed + i * 31);
    float hy = hash01(cy, cx, seed + i * 57);
    int px = cx + ox - r + static_cast<int>(hx * 2.f * r);
    int py = cy + oy - r + static_cast<int>(hy * 2.f * r);
    Col c = (i % 2 == 0) ? pal::kLeaf5 : pal::kLeaf0;
    gfx::px(px, py, gfx::fade(c, 0.8f));
  }
}

void drawFallenCrown(int bx, int by, float rotRad, const core::Entity& e) {
  int fx = bx + static_cast<int>(std::sin(rotRad) * 20.f);
  int fy = by - static_cast<int>(std::cos(rotRad) * 20.f);
  drawBlob(fx, fy, 10, pal::kLeaf2, treeSeed(e) + 9, true);
  drawBlob(fx - 4, fy - 3, 6, pal::kLeaf3, treeSeed(e) + 10, true);
  drawBlob(fx + 5, fy + 2, 5, pal::kLeaf1, treeSeed(e) + 11, true);
}

}  // namespace

void drawTree(const DrawCtx& c, const core::Entity& e) {
  Vec2 s = c.cam->toScreen(e.pos);
  int bx = static_cast<int>(s.x);
  // Корни и ствол рисуются от основания, крона — выше по экрану.
  int by = static_cast<int>(s.y);
  float sway = c.fx ? c.fx->sway.angle(e.id) : 0.f;
  if (e.state == EntState::FALLING) {
    float p = 0.f;
    if (c.ses && c.ses->reg.object("tree")) {
      int fallMs = c.ses->reg.object("tree")->fallMs;
      float dur = static_cast<float>(fallMs > 0 ? fallMs : 700) / 1000.f;
      p = core::clampf(e.fallT / dur, 0.f, 1.f);
    }
    float rot = 1.535f * p * p;
    drawTrunk(bx, by, rot, e);
    drawFallenCrown(bx, by, rot, e);
    return;
  }
  drawShadowEllipse(bx, by + 1, 12, 5, pal::kSoil0, 0.55f);
  drawTrunk(bx, by, 0.f, e);
  int bob = static_cast<int>(std::sin(c.time * 1.3f + static_cast<float>(e.id)) * 1.2f);
  drawCrown(bx + static_cast<int>(sway * 14.f), by - 36 + bob, 17, e, sway, c.fx ? 0.f : 1.f);
  if (e.id == c.hoverTreeId) {
    gfx::ring(bx + static_cast<int>(sway * 14.f), by - 36, 19, 1,
              gfx::fade(pal::kUiAccent, 0.8f));
  }
}

void drawStump(const DrawCtx& c, const core::Entity& e) {
  Vec2 s = c.cam->toScreen(e.pos);
  int bx = static_cast<int>(s.x);
  int by = static_cast<int>(s.y);
  gfx::ellipse(bx, by + 1, 7, 4, gfx::fade(pal::kSoil0, 0.6f));
  gfx::rect(bx - 5, by - 6, 10, 6, pal::kWood2);
  gfx::rect(bx - 5, by - 6, 10, 1, pal::kWood4);
  gfx::rect(bx - 5, by - 2, 10, 1, pal::kWood1);
  gfx::ellipse(bx, by - 6, 5, 2, pal::kWood5);
  gfx::ellipse(bx, by - 6, 3, 1, pal::kWood4);
  gfx::px(bx, by - 6, pal::kWood2);
  gfx::rect(bx + 4, by - 4, 1, 3, pal::kWood0);
  if (e.id == c.hoverTreeId) gfx::ring(bx, by - 4, 9, 1, gfx::fade(pal::kUiAccent, 0.8f));
}

void drawWorkbench(const DrawCtx& c, const core::Entity& e) {
  Vec2 s = c.cam->toScreen(e.pos);
  int bx = static_cast<int>(s.x);
  int by = static_cast<int>(s.y);
  gfx::rect(bx - 9, by - 10, 18, 4, pal::kWood4);
  gfx::rect(bx - 9, by - 10, 18, 1, pal::kWood5);
  gfx::rect(bx - 9, by - 7, 18, 6, pal::kWood3);
  gfx::rect(bx - 9, by - 2, 18, 1, pal::kWood1);
  gfx::rect(bx - 8, by - 1, 2, 5, pal::kWood2);
  gfx::rect(bx + 6, by - 1, 2, 5, pal::kWood2);
  gfx::rect(bx - 6, by - 13, 5, 3, pal::kSoil4);
  gfx::rect(bx - 5, by - 13, 1, 3, pal::kWood1);
  gfx::rect(bx + 3, by - 12, 5, 2, pal::kCopper1);
  gfx::px(bx + 4, by - 13, pal::kCopper2);
  // Тёплая свеча-фонарь у верстака (подсветка ночью в drawLights).
  gfx::rect(bx + 6, by - 16, 2, 3, pal::kLinen1);
  gfx::px(bx + 6, by - 17, pal::kAmber1);
  gfx::px(bx + 7, by - 17, pal::kAmber1);
  (void)e;
  (void)c;
}

void drawDrop(const DrawCtx& c, const core::Entity& e) {
  Vec2 s = c.cam->toScreen(e.pos);
  float bob = std::sin(c.time * 3.f + static_cast<float>(e.id)) * 1.2f;
  int bx = static_cast<int>(s.x);
  int by = static_cast<int>(s.y + bob);
  gfx::ellipse(bx, by + 5, 4, 2, gfx::fade(pal::kSoil0, 0.5f));
  const core::ItemDef* def = c.ses->reg.item(e.item);
  std::string shape = def ? def->shape : "log";
  drawItemIcon(shape, bx - 8, by - 12);
  if (c.time > 0.f) {
    float gl = 0.5f + 0.5f * std::sin(c.time * 4.f + static_cast<float>(e.id));
    gfx::px(bx - 5, by - 11, gfx::fade(pal::kUiAccent, 0.35f + 0.35f * gl));
  }
}

void drawGhost(const DrawCtx& c) {
  if (!c.ghostOn) return;
  Vec2 s = c.cam->toScreen(c.ghost);
  int bx = static_cast<int>(s.x);
  int by = static_cast<int>(s.y);
  Col tint = c.ghostOk ? pal::kUiGood : pal::kUiBad;
  gfx::rect(bx - 8, by - 8, 16, 16, gfx::fade(tint, 0.28f));
  gfx::rectLine(bx - 8, by - 8, 16, 16, 1, gfx::fade(tint, 0.9f));
  gfx::rect(bx - 9, by - 10, 18, 4, gfx::fade(pal::kWood4, 0.5f));
  gfx::rect(bx - 8, by - 1, 2, 5, gfx::fade(pal::kWood2, 0.5f));
  gfx::rect(bx + 6, by - 1, 2, 5, gfx::fade(pal::kWood2, 0.5f));
}

}  // namespace rnd end
