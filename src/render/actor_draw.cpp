// actor_draw.cpp — фигура игрока по скелету: тень, шарф, ноги, корпус, голова, кисти.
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

// Шарф: узкие сегменты от узла к узлу, тень снизу, блик сверху.
void drawScarf(const DrawCtx& c, const phys::ActorRig& rig) {
  int n = phys::ActorRig::kScarfSegs;
  Vec2 p0 = c.cam->toScreen(rig.scarf[0]) + Vec2{0.f, -11.f};
  for (int i = 1; i < n; ++i) {
    Vec2 p1 = c.cam->toScreen(rig.scarf[i]) + Vec2{0.f, -11.f};
    int t = i < 3 ? 3 : 2;
    int x0 = rxi(p0.x), y0 = rxi(p0.y), x1 = rxi(p1.x), y1 = rxi(p1.y);
    gfx::line(x0, y0 + 1, x1, y1 + 1, t, pal::kCloth0);
    gfx::line(x0, y0, x1, y1, t, pal::kCloth1);
    gfx::line(x0, y0 - 1, x1, y1 - 1, 1, pal::kCloth2);
    p0 = p1;
  }
}

// Ноги (линии 2 px) и обувь: сапоги, если надет слот ступней.
void drawLegs(const DrawCtx& c, const phys::ActorRig& rig,
              const ActorLight& lt) {
  bool boots = !c.ses->equip.slots[core::EQ_FEET].empty();
  Vec2 hipS = c.cam->toScreen(rig.hip);
  Vec2 fl = c.cam->toScreen(rig.footL) - Vec2{0.f, rig.footLiftL * 3.0f};
  Vec2 fr = c.cam->toScreen(rig.footR) - Vec2{0.f, rig.footLiftR * 3.0f};
  gfx::line(rxi(hipS.x) - 1, rxi(hipS.y), rxi(fl.x), rxi(fl.y), 2, pal::kWood1);
  gfx::line(rxi(hipS.x) + 1, rxi(hipS.y), rxi(fr.x), rxi(fr.y), 2, pal::kWood2);
  Col b = boots ? pal::kWood3 : pal::kWood2;
  Col h = boots ? pal::kWood4 : pal::kWood3;
  Col s = boots ? pal::kWood0 : pal::kWood1;
  shadedRect(rxi(fl.x) - 1, rxi(fl.y) - 1, 3, 2, b, h, s, lt);
  shadedRect(rxi(fr.x) - 1, rxi(fr.y) - 1, 3, 2, b, h, s, lt);
}

// Корпус 8x8: броня из коры либо туника, пояс, амулет.
void drawTorso(const DrawCtx& c, const phys::ActorRig& rig,
               const ActorLight& lt) {
  const core::Equipment& eq = c.ses->equip;
  bool armor = !eq.slots[core::EQ_CHEST].empty();
  Vec2 cs = c.cam->toScreen(rig.chest);
  int x = rxi(cs.x) - 4;
  int y = rxi(cs.y) - 13;
  if (armor) {
    shadedRect(x, y, 8, 8, pal::kWood3, pal::kWood5, pal::kWood1, lt);
    gfx::rect(x + 1, y + 2, 6, 2, pal::kWood5);
    gfx::px(x + 3, y + 3, pal::kWood1);
    gfx::px(x + 4, y + 3, pal::kWood1);
  } else {
    shadedRect(x, y, 8, 8, pal::kCloth1, pal::kCloth2, pal::kCloth0, lt);
  }
  gfx::rect(x, y + 7, 8, 1, pal::kWood0);
  if (!eq.slots[core::EQ_AMULET].empty()) {
    gfx::px(x + 3, y + 2, pal::kAmber1);
    gfx::px(x + 4, y + 2, pal::kAmber1);
    gfx::px(x + 3, y + 3, pal::kAmber0);
    gfx::px(x + 4, y + 3, pal::kAmber0);
  }
}

// Голова 6x6: лицо, волосы, глаза по взгляду, деревянный шлем.
void drawHead(const DrawCtx& c, const phys::ActorRig& rig,
              const ActorLight& lt) {
  bool helmet = !c.ses->equip.slots[core::EQ_HEAD].empty();
  Vec2 hs = c.cam->toScreen(rig.head);
  int x = rxi(hs.x) - 3;
  int y = rxi(hs.y) - 17;
  shadedRect(x, y, 6, 6, pal::kSkin2, pal::kSkin1, pal::kSkin0, lt);
  gfx::rect(x, y, 6, 2, pal::kHair2);
  gfx::rect(x, y + 2, 1, 1, pal::kHair1);
  gfx::rect(x + 5, y + 2, 1, 1, pal::kHair1);
  if (rig.lookDir.y >= -0.35f) {
    int sh = rxi(rig.lookDir.x * 1.5f);
    gfx::px(x + 1 + sh, y + 3, pal::kInk);
    gfx::px(x + 4 + sh, y + 3, pal::kInk);
  }
  if (helmet) {
    shadedRect(x - 1, y - 2, 8, 4, pal::kWood3, pal::kWood5, pal::kWood1, lt);
    gfx::rect(x - 1, y - 2, 8, 1, pal::kWood5);
    gfx::rect(x - 1, y + 1, 8, 1, pal::kWood1);
    gfx::rect(x + 2, y - 3, 2, 1, pal::kWood4);
  }
}

// Кисти 3x3 (перчатки или кожа).
void drawHands(const DrawCtx& c, const phys::ActorRig& rig,
               const ActorLight& lt) {
  bool gloves = !c.ses->equip.slots[core::EQ_GLOVES].empty();
  Col b = gloves ? pal::kLinen1 : pal::kSkin2;
  Col h = gloves ? pal::kLinen1 : pal::kSkin1;
  Col s = gloves ? pal::kLinen0 : pal::kSkin0;
  Vec2 hl = c.cam->toScreen(rig.handL);
  Vec2 hr = c.cam->toScreen(rig.handR);
  shadedRect(rxi(hl.x) - 1, rxi(hl.y) - 10, 3, 3, b, h, s, lt);
  shadedRect(rxi(hr.x) - 1, rxi(hr.y) - 10, 3, 3, b, h, s, lt);
}

// Топор: рукоять 10 px по углу замаха, головка 4x4, след движения.
void drawAxe(const DrawCtx& c, const phys::ActorRig& rig,
             const ActorLight& lt) {
  const core::Equipment& eq = c.ses->equip;
  const core::ItemDef* def = c.ses->reg.item(eq.toolInHands());
  if (!def || def->shape != "axe") return;
  Vec2 hr = c.cam->toScreen(rig.handR);
  Vec2 grip{static_cast<float>(rxi(hr.x)), static_cast<float>(rxi(hr.y)) - 9.f};
  float a = rig.swingAngle;
  Vec2 dir{std::cos(a), std::sin(a)};
  if (c.ses->player.swinging && rig.swingArc > 0.1f && rig.swingArc < 0.92f) {
    for (int i = 1; i <= 3; ++i) {
      float ta = a - 0.30f * static_cast<float>(i);
      Vec2 tp = grip + Vec2{std::cos(ta), std::sin(ta)} * 10.f;
      gfx::px(rxi(tp.x), rxi(tp.y), gfx::fade(pal::kUiText,
                                              0.9f - 0.25f * static_cast<float>(i)));
    }
  }
  Vec2 tip = grip + dir * 10.f;
  gfx::line(rxi(grip.x), rxi(grip.y), rxi(tip.x), rxi(tip.y), 2, pal::kWood3);
  gfx::line(rxi(grip.x), rxi(grip.y) - 1, rxi(tip.x), rxi(tip.y) - 1, 1,
            pal::kWood5);
  shadedRect(rxi(tip.x) - 2, rxi(tip.y) - 2, 4, 4, pal::kSoil4, pal::kLinen1,
             pal::kSoil3, lt);
}

}  // namespace

void drawActorSkeleton(const DrawCtx& c) {
  if (!c.ses || !c.cam || !c.fx) return;
  const core::Player& pl = c.ses->player;
  phys::ActorRig fallback;
  const phys::ActorRig* rig = &c.fx->actor;
  if (!rig->init) {
    fallback.reset(pl.pos);
    rig = &fallback;
  }
  ActorLight lt = computeActorLight(c);
  Vec2 ps = c.cam->toScreen(pl.pos);
  int bx = rxi(ps.x), by = rxi(ps.y);
  bool moving = pl.moved > 0.01f;
  drawShadowEllipse(bx, by + 1, 7, 4, pal::kSoil0, 0.6f);
  if (moving) {
    float f = std::fmod(pl.walkPhase * 0.5f, 1.f);
    gfx::ellipse(bx, by + 1, 5 + rxi(f * 3.f), 2,
                 gfx::fade(pal::kSoil3, 0.25f * (1.f - f)));
  }
  if (pl.hitFlash > 0.f)
    gfx::ellipse(bx, by - 2, 8, 3, gfx::fade(pal::kUiGood, pl.hitFlash));
  bool behind = rig->lookDir.y >= -0.25f;
  if (behind) drawScarf(c, *rig);
  drawLegs(c, *rig, lt);
  drawTorso(c, *rig, lt);
  if (!behind) drawScarf(c, *rig);
  drawHead(c, *rig, lt);
  drawHands(c, *rig, lt);
  drawAxe(c, *rig, lt);
}

}  // namespace rnd end
