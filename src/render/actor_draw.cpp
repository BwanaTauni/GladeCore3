// actor_draw.cpp — герой из облака атомов в буфере FHD: тень 34x14, ленты
// движения, пиксели разного размера и прозрачности, добавка свечения при жаре.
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

// Цвет атома по материалу и номеру (оттенки из палитры, без литералов).
Col atomColor(std::uint8_t mat, int idx) {
  int v = idx % 3;
  switch (mat) {
    case 0: return v == 0 ? pal::kCloth0 : (v == 1 ? pal::kCloth1 : pal::kCloth2);
    case 1: return v == 0 ? pal::kWood1 : (v == 1 ? pal::kWood3 : pal::kWood5);
    case 2: return (idx % 2 == 0) ? pal::kAmber1 : pal::kUiText;
    case 3: return v == 0 ? pal::kCloth2 : (v == 1 ? pal::kAmber0 : pal::kSkyDusk);
    case 4: return v == 0 ? pal::kSoil4 : (v == 1 ? pal::kLinen1 : pal::kGlowCold);
    case 6: return v == 0 ? pal::kHair0 : (v == 1 ? pal::kHair1 : pal::kWood0);
    default: return (idx % 2 == 0) ? pal::kAmber0 : pal::kAmber1;
  }
}

// Свет на атоме: яркость по ключевому свету, тёплый обод верстака, жар.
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

// Цвет свечения по материалу: сталь — холодный, пламя — тёплый.
Col glowColor(std::uint8_t mat) {
  return mat == 4 ? pal::kGlowCold : pal::kGlowWarm;
}

// Лента движения: атомы быстрее 45 px/с тянут сужающийся полупрозрачный хвост.
void drawRibbon(Vec2 p, Vec2 vel, Col c, float size, float scale) {
  float sp = core::len(vel);
  if (sp <= 45.f * scale) return;
  Vec2 d = vel * (1.f / sp);
  float len = core::clampf(sp * 0.085f, 2.f, 16.f) * scale;
  int w = std::max(1, rxi(size * scale * 0.6f));
  for (int i = 0; i < 3; ++i) {
    float f0 = static_cast<float>(i) / 3.f;
    float f1 = static_cast<float>(i + 1) / 3.f;
    Vec2 a = p - d * (len * f0);
    Vec2 b = p - d * (len * f1);
    float al = 0.5f * (1.f - f0);
    gfx::line(rxi(a.x), rxi(a.y), rxi(b.x), rxi(b.y), w, gfx::fade(c, al));
  }
}

// Один атом: лента, квадрат size*scale px с прозрачностью, добавка свечения.
void drawAtom(Vec2 p, const phys::BodyAtom& a, Col col, float scale) {
  float sz = a.size * scale;
  int w = std::max(1, rxi(sz));
  int x = rxi(p.x - sz * 0.5f);
  int y = rxi(p.y - sz * 0.5f);
  gfx::rect(x, y, w, w, gfx::fade(col, a.alpha));
  if (a.heat > 0.45f) {
    float t = (a.heat - 0.45f) / 0.55f;
    int r = std::max(2, rxi(sz * 1.1f));
    gfx::setAdditive(true);
    gfx::rect(x - 1, y - 1, w + 2, w + 2, gfx::fade(glowColor(a.matId), 0.14f * t));
    gfx::circle(x + w / 2, y + w / 2, r, gfx::fade(glowColor(a.matId), 0.08f * t));
    gfx::setAdditive(false);
  }
}

// Все атомы облака: переводим мир в пиксели буфера (масштаб кадра).
void drawAtoms(const DrawCtx& c, const phys::ActorAtomCloud& cloud,
               const ActorLight& lt, Vec2 base, Vec2 pl, float zoom) {
  float scale = c.fx ? (c.fx->actor.scale > 0.05f ? c.fx->actor.scale : 0.05f) : 1.f;
  for (int i = 0; i < cloud.count; ++i) {
    const phys::BodyAtom& a = cloud.atoms[static_cast<std::size_t>(i)];
    Vec2 rel = a.pos - pl;
    Vec2 p{base.x + rel.x * zoom, base.y + rel.y * zoom};
    Vec2 vel = a.vel * zoom;
    Col col = litColor(atomColor(a.matId, i), a.matId, a.heat, rel, lt);
    drawRibbon(p, vel, col, a.size, scale);
    drawAtom(p, a, col, scale);
  }
}

// Тень на земле 34x14 * scale, кольцо шага и вспышка удара (в px буфера).
void drawShadow(const core::Player& pl, Vec2 base, float scale) {
  int bx = rxi(base.x), by = rxi(base.y);
  int rx = std::max(4, rxi(34.f * scale));
  int ry = std::max(2, rxi(14.f * scale));
  drawShadowEllipse(bx, by + rxi(3.f * scale), rx, ry, pal::kSoil0, 0.6f);
  if (pl.moved > 0.01f) {
    float f = std::fmod(pl.walkPhase * 0.5f, 1.f);
    gfx::ellipse(bx, by + rxi(3.f * scale), rxi((18.f + f * 12.f) * scale),
                 rxi(5.f * scale), gfx::fade(pal::kSoil3, 0.25f * (1.f - f)));
  }
  if (pl.hitFlash > 0.f)
    gfx::ellipse(bx, by - rxi(8.f * scale), rxi(40.f * scale),
                 rxi(14.f * scale), gfx::fade(pal::kUiGood, pl.hitFlash));
}

}  // namespace

void drawActorSkeleton(const DrawCtx& c) {
  if (!c.ses || !c.cam || !c.fx) return;
  const core::Player& pl = c.ses->player;
  Vec2 scr = c.cam->toScreen(pl.pos);
  float bx = 0.f, by = 0.f;
  gfx::logicalToPhys(scr.x, scr.y, bx, by);  // до перехода в физический режим
  float scale = c.fx->actor.scale > 0.05f ? c.fx->actor.scale : 0.05f;
  float zoom = gfx::zoom();
  Vec2 base{bx, by};
  gfx::beginPhysical();
  drawShadow(pl, base, scale);
  const phys::ActorAtomCloud& cloud = c.fx->atoms;
  if (cloud.count > 0) {
    ActorLight lt = computeActorLight(c);
    drawAtoms(c, cloud, lt, base, pl.pos, zoom);
  }
  gfx::endPhysical();
}

}  // namespace rnd end
