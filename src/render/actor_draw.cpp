// actor_draw.cpp — герой из облака атомов: тень, пиксели, следы, жар и свечение.
#include "actor_draw.hpp"

#include <cmath>

#include "actor_shade.hpp"
#include "palette.hpp"
#include "proc_shapes.hpp"

namespace rnd {

using core::Vec2;
using gfx::Col;

namespace {

int rxi(float v) { return static_cast<int>(std::lround(v)); }

// Цвет атома по материалу и номеру (три оттенка на материал из палитры).
Col atomColor(std::uint8_t mat, int idx) {
  int v = idx % 3;
  switch (mat) {
    case 0: return v == 0 ? pal::kCloth0 : (v == 1 ? pal::kCloth1 : pal::kCloth2);
    case 1: return v == 0 ? pal::kWood1 : (v == 1 ? pal::kWood3 : pal::kWood5);
    case 2: return (idx % 2 == 0) ? pal::kAmber1 : pal::kUiText;
    case 3: return v == 0 ? pal::kCloth2 : (v == 1 ? pal::kAmber0 : pal::kSkyDusk);
    case 4: return v == 0 ? pal::kSoil4 : (v == 1 ? pal::kLinen1 : pal::kGlowCold);
    default: return (idx % 2 == 0) ? pal::kAmber0 : pal::kAmber1;
  }
}

// Свет на атоме: яркость по ключевому свету, тёплый обод у верстака, жар.
Col litColor(Col c, std::uint8_t mat, float heat, Vec2 rel,
             const ActorLight& lt) {
  float k = 0.72f + 0.28f * core::clampf(lt.keyStrength, 0.f, 1.f);
  c = gfx::scaleC(c, k, k, k);
  if (lt.warmGlow > 0.12f && core::dot(core::norm(rel), lt.warmDir) > 0.25f)
    c = gfx::mix(c, pal::kLampWarm, 0.32f * lt.warmGlow);
  if (heat > 0.3f) {
    float t = (heat - 0.3f) / 0.7f;
    Col glow = mat == 4 ? pal::kGlowCold
             : (mat == 2 || mat == 3 ? pal::kGlowWarm : pal::kAmber1);
    c = gfx::mix(c, glow, 0.65f * t);
  }
  return c;
}

// Воздушный след: при скорости > 35 px/с тянем 2 тающих пикселя назад.
void drawTrail(Vec2 p, Vec2 vel, Col c) {
  float sp = core::len(vel);
  if (sp <= 35.f) return;
  Vec2 d = vel * (1.f / sp);
  float len = core::clampf(sp / 120.f, 0.f, 1.f) * 3.f + 1.f;
  for (int i = 1; i <= 2; ++i) {
    Vec2 q = p - d * (len * static_cast<float>(i) * 0.5f);
    gfx::px(rxi(q.x), rxi(q.y), gfx::fade(c, 0.55f - 0.2f * static_cast<float>(i)));
  }
}

// Один атом: 1x1 или 2x2, след, добавка свечения при жаре > 0.3.
void drawAtom(const DrawCtx& c, const phys::BodyAtom& a, int idx, Vec2 rel,
              const ActorLight& lt) {
  Col col = litColor(atomColor(a.matId, idx), a.matId, a.heat, rel, lt);
  Vec2 p = c.cam->toScreen(a.pos);
  drawTrail(p, a.vel, col);
  int x = rxi(p.x), y = rxi(p.y);
  bool ember = a.matId == 5;
  if (ember) gfx::px(x, y, col);
  else gfx::rect(x, y, 2, 2, col);
  if (a.heat > 0.3f) {
    gfx::setAdditive(true);
    gfx::px(x, y, gfx::fade(a.matId == 4 ? pal::kGlowCold : pal::kGlowWarm,
                            0.35f * a.heat));
    gfx::setAdditive(false);
  }
}

// Все атомы облака: тень->пиксели, сортировка не нужна (точки 1-2 px).
void drawAtoms(const DrawCtx& c, const phys::ActorAtomCloud& cloud,
               const ActorLight& lt) {
  Vec2 pl = c.ses->player.pos;
  for (int i = 0; i < cloud.count; ++i) {
    const phys::BodyAtom& a = cloud.atoms[static_cast<std::size_t>(i)];
    drawAtom(c, a, i, a.pos - pl, lt);
  }
}

// Тень на земле, кольцо шага и вспышка удара под героем.
void drawShadow(const DrawCtx& c, const core::Player& pl) {
  Vec2 ps = c.cam->toScreen(pl.pos);
  int bx = rxi(ps.x), by = rxi(ps.y);
  drawShadowEllipse(bx, by + 1, 14, 7, pal::kSoil0, 0.6f);
  if (pl.moved > 0.01f) {
    float f = std::fmod(pl.walkPhase * 0.5f, 1.f);
    gfx::ellipse(bx, by + 1, 9 + rxi(f * 5.f), 3,
                 gfx::fade(pal::kSoil3, 0.25f * (1.f - f)));
  }
  if (pl.hitFlash > 0.f)
    gfx::ellipse(bx, by - 4, 16, 6, gfx::fade(pal::kUiGood, pl.hitFlash));
}

}  // namespace

void drawActorSkeleton(const DrawCtx& c) {
  if (!c.ses || !c.cam || !c.fx) return;
  const core::Player& pl = c.ses->player;
  drawShadow(c, pl);
  const phys::ActorAtomCloud& cloud = c.fx->atoms;
  if (cloud.count <= 0) return;
  ActorLight lt = computeActorLight(c);
  drawAtoms(c, cloud, lt);
}

}  // namespace rnd end
