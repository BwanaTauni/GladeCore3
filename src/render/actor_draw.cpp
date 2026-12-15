// actor_draw.cpp — герой ~50 px по скелету: тень, шарф, ноги, торс, руки, голова, топор.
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

// Шарф: лента от воротника к хвосту, 6 px -> 2 px, контур, тень, тело, блик.
void drawScarf(const DrawCtx& c, const phys::ActorRig& rig) {
  Vec2 p0 = c.cam->toScreen(rig.scarf[0]);
  for (int i = 1; i < phys::ActorRig::kScarfSegs; ++i) {
    Vec2 p1 = c.cam->toScreen(rig.scarf[i]);
    int t = 7 - i < 2 ? 2 : 7 - i;
    int x0 = rxi(p0.x), y0 = rxi(p0.y), x1 = rxi(p1.x), y1 = rxi(p1.y);
    gfx::line(x0, y0, x1, y1, t + 2, pal::kInk);
    gfx::line(x0, y0 + 1, x1, y1 + 1, t, pal::kCloth0);
    gfx::line(x0, y0, x1, y1, t, pal::kCloth1);
    gfx::line(x0, y0 - 1, x1, y1 - 1, 2, pal::kCloth2);
    if (i == phys::ActorRig::kScarfSegs - 1) {
      Vec2 tip = p1 + core::norm(p1 - p0) * 2.f;
      gfx::px(rxi(tip.x), rxi(tip.y) - 1, pal::kCloth2);
      gfx::px(rxi(tip.x), rxi(tip.y) + 1, pal::kCloth0);
    }
    p0 = p1;
  }
}

// Башмак 6x4 с контуром и тёмной подошвой.
void shadeBoot(int fx, int fy, bool boots, const ActorLight& lt) {
  Col b = boots ? pal::kWood3 : pal::kWood2;
  Col h = boots ? pal::kWood4 : pal::kWood3;
  Col s = boots ? pal::kWood0 : pal::kWood1;
  shadedRect(fx - 3, fy - 4, 6, 4, b, h, s, lt, true);
  gfx::rect(fx - 3, fy - 1, 6, 1, pal::kWood0);
  gfx::px(fx - 3, fy - 1, pal::kInk);
  gfx::px(fx + 2, fy - 1, pal::kInk);
}

// Одна нога: бедро 4 px, голень 3 px (с контуром), башмак 6x4.
void drawLeg(Vec2 hip, Vec2 foot, float lift, bool left, bool boots,
             const ActorLight& lt) {
  int off = left ? -3 : 3;
  int hx = rxi(hip.x) + off, hy = rxi(hip.y);
  int kx = rxi((hip.x + static_cast<float>(off) + foot.x) * 0.5f +
               (left ? 1.6f : -1.6f));
  int ky = rxi((hip.y + foot.y) * 0.5f - 1.f - lift * 2.f);
  int fx = rxi(foot.x), fy = rxi(foot.y);
  Col thigh = left ? pal::kWood1 : pal::kWood2;
  Col shin = left ? pal::kWood2 : pal::kWood3;
  gfx::line(hx, hy, kx, ky, 6, pal::kInk);
  gfx::line(hx, hy, kx, ky, 4, thigh);
  gfx::line(kx, ky, fx, fy - 3, 5, pal::kInk);
  gfx::line(kx, ky, fx, fy - 3, 3, shin);
  shadeBoot(fx, fy, boots, lt);
}

// Ноги: левая и правая от бёдер к ступням с подъёмом.
void drawLegs(const DrawCtx& c, const phys::ActorRig& rig,
              const ActorLight& lt) {
  bool boots = !c.ses->equip.slots[core::EQ_FEET].empty();
  Vec2 hipS = c.cam->toScreen(rig.hip);
  Vec2 fl = c.cam->toScreen(rig.footL) - Vec2{0.f, rig.footLiftL * 6.0f};
  Vec2 fr = c.cam->toScreen(rig.footR) - Vec2{0.f, rig.footLiftR * 6.0f};
  drawLeg(hipS, fr, rig.footLiftR, false, boots, lt);
  drawLeg(hipS, fl, rig.footLiftL, true, boots, lt);
}

// Броня из коры: наплечники и нагрудные пластины поверх туники.
void drawArmorDetail(int sx, int sy, const ActorLight& lt) {
  shadedRect(sx - 1, sy - 1, 5, 4, pal::kWood4, pal::kWood5, pal::kWood1, lt,
             true);
  shadedRect(sx + 12, sy - 1, 5, 4, pal::kWood4, pal::kWood5, pal::kWood1, lt,
             true);
  gfx::rect(sx + 4, sy + 4, 8, 2, pal::kWood5);
  gfx::rect(sx + 7, sy + 3, 2, 4, pal::kWood4);
  gfx::px(sx + 3, sy + 5, pal::kWood1); gfx::px(sx + 12, sy + 5, pal::kWood1);
}

// Торс: плечи 16x9, талия 12x7, пояс с пряжкой, броня, амулет.
void drawTorso(const DrawCtx& c, const phys::ActorRig& rig,
               const ActorLight& lt) {
  const core::Equipment& eq = c.ses->equip;
  bool armor = !eq.slots[core::EQ_CHEST].empty();
  Vec2 cs = c.cam->toScreen(rig.chest);
  int cx = rxi(cs.x), cy = rxi(cs.y);
  int sx = cx - 8, sy = cy - 22, wx = cx - 6, wy = cy - 14;
  Col b = armor ? pal::kWood3 : pal::kCloth1;
  Col h = armor ? pal::kWood5 : pal::kCloth2;
  Col s = armor ? pal::kWood1 : pal::kCloth0;
  gfx::rect(cx - 2, sy + 7, 4, 4, pal::kSkin0);
  shadedRect(sx, sy, 16, 9, b, h, s, lt, true);
  shadedRect(wx, wy, 12, 7, b, h, s, lt, true);
  if (armor) drawArmorDetail(sx, sy, lt);
  gfx::rect(wx, wy + 5, 12, 2, pal::kInk);
  gfx::rect(wx + 1, wy + 5, 10, 1, pal::kWood0);
  gfx::rect(cx - 1, wy + 5, 2, 2, pal::kCopper2);
  if (!eq.slots[core::EQ_AMULET].empty()) {
    gfx::rect(cx - 2, sy + 2, 4, 4, pal::kAmber0);
    gfx::rect(cx - 1, sy + 3, 2, 2, pal::kAmber1);
    gfx::line(sx + 4, sy + 1, cx - 2, sy + 3, 1, pal::kCopper1);
    gfx::line(sx + 11, sy + 1, cx + 1, sy + 3, 1, pal::kCopper1);
  }
}

// Руки: плечо -> локоть (3 px) -> кисть; контур, рукав, кисти 4x4.
void drawArms(const DrawCtx& c, const phys::ActorRig& rig,
              const ActorLight& lt) {
  bool gloves = !c.ses->equip.slots[core::EQ_GLOVES].empty();
  Vec2 cs = c.cam->toScreen(rig.chest);
  Vec2 el = c.cam->toScreen(rig.elbowL), er = c.cam->toScreen(rig.elbowR);
  Vec2 hl = c.cam->toScreen(rig.handL), hr = c.cam->toScreen(rig.handR);
  int slx = rxi(cs.x - 8.5f), srx = rxi(cs.x + 8.5f), sy = rxi(cs.y - 17.f);
  gfx::line(slx, sy, rxi(el.x), rxi(el.y), 5, pal::kInk);
  gfx::line(rxi(el.x), rxi(el.y), rxi(hl.x), rxi(hl.y), 5, pal::kInk);
  gfx::line(slx, sy, rxi(el.x), rxi(el.y), 3, pal::kCloth0);
  gfx::line(rxi(el.x), rxi(el.y), rxi(hl.x), rxi(hl.y), 3, pal::kCloth0);
  gfx::line(srx, sy, rxi(er.x), rxi(er.y), 5, pal::kInk);
  gfx::line(rxi(er.x), rxi(er.y), rxi(hr.x), rxi(hr.y), 5, pal::kInk);
  gfx::line(srx, sy, rxi(er.x), rxi(er.y), 3, pal::kCloth1);
  gfx::line(rxi(er.x), rxi(er.y), rxi(hr.x), rxi(hr.y), 3, pal::kCloth1);
  Col hb = gloves ? pal::kLinen1 : pal::kSkin2;
  Col hh = gloves ? pal::kLinen1 : pal::kSkin1;
  Col hs = gloves ? pal::kLinen0 : pal::kSkin0;
  shadedRect(rxi(hl.x) - 2, rxi(hl.y) - 2, 4, 4, hb, hh, hs, lt, true);
  shadedRect(rxi(hr.x) - 2, rxi(hr.y) - 2, 4, 4, hb, hh, hs, lt, true);
}

// Деревянный шлем: купол, гребень, козырёк-щель, заклёпки.
void drawHelmet(int x, int y, const ActorLight& lt) {
  shadedRect(x - 1, y - 4, 14, 6, pal::kWood3, pal::kWood5, pal::kWood1, lt,
             true);
  gfx::rect(x + 3, y - 6, 8, 2, pal::kWood4);
  gfx::rect(x + 5, y - 7, 4, 1, pal::kWood5);
  gfx::rect(x, y + 1, 12, 1, pal::kWood0);
  gfx::rect(x + 1, y + 2, 10, 1, pal::kInk);
  gfx::px(x + 2, y - 2, pal::kWood5);
  gfx::px(x + 10, y - 2, pal::kWood1);
}

// Голова 12x12: лицо, волосы/складки, глаза 2x2 по взгляду, шлем.
void drawHead(const DrawCtx& c, const phys::ActorRig& rig,
              const ActorLight& lt) {
  bool helmet = !c.ses->equip.slots[core::EQ_HEAD].empty();
  Vec2 hs = c.cam->toScreen(rig.head);
  int x = rxi(hs.x) - 6, y = rxi(hs.y) - 35;
  shadedRect(x, y, 12, 12, pal::kSkin1, pal::kSkin2, pal::kSkin0, lt, true);
  gfx::rect(x, y, 12, 4, pal::kHair2);
  gfx::rect(x, y + 4, 12, 1, pal::kHair1);
  gfx::rect(x, y + 5, 2, 3, pal::kHair1);
  gfx::rect(x + 10, y + 5, 2, 3, pal::kHair1);
  gfx::px(x + 4, y + 2, pal::kInk); gfx::px(x + 8, y + 2, pal::kInk);
  if (rig.lookDir.y >= -0.35f) {
    int ax = rxi(rig.lookDir.x * 2.5f);
    gfx::rect(x + 2 + ax, y + 7, 2, 2, pal::kInk);
    gfx::rect(x + 8 + ax, y + 7, 2, 2, pal::kInk);
    gfx::px(x + 2 + ax, y + 7, pal::kLinen1);
    gfx::px(x + 8 + ax, y + 7, pal::kLinen1);
  } else {
    gfx::rect(x + 3, y + 7, 6, 1, pal::kHair1);
    gfx::rect(x + 4, y + 9, 4, 1, pal::kHair0);
  }
  if (helmet) drawHelmet(x, y, lt);
}

// Острие топора 8x7: скос к лезвию, блик кромки, проушина под рукоять.
void drawBlade(int hx, int hy, bool rightSide, const ActorLight& lt) {
  shadedRect(hx, hy, 8, 7, pal::kSoil4, pal::kLinen1, pal::kSoil3, lt, true);
  int edge = rightSide ? hx + 7 : hx;
  int back = rightSide ? hx + 1 : hx + 6;
  gfx::rect(back, hy + 1, 1, 5, pal::kSoil3);
  gfx::rect(edge, hy + 1, 1, 5, pal::kLinen1);
  gfx::px(edge, hy + 0, pal::kSoil4);
  gfx::px(edge, hy + 6, pal::kSoil4);
  gfx::px(hx + 3, hy + 3, pal::kInk); gfx::px(hx + 4, hy + 3, pal::kInk);
}

// Топор: рукоять 18 px по углу замаха, головка 8x7, дуга удара из 5 точек.
void drawAxe(const DrawCtx& c, const phys::ActorRig& rig,
             const ActorLight& lt) {
  const core::ItemDef* def = c.ses->reg.item(c.ses->equip.toolInHands());
  if (!def || def->shape != "axe") return;
  Vec2 hs = c.cam->toScreen(rig.handR);
  Vec2 grip{static_cast<float>(rxi(hs.x)), static_cast<float>(rxi(hs.y))};
  float a = rig.swingAngle;
  Vec2 dir = core::fromAngle(a);
  if (c.ses->player.swinging && rig.swingArc > 0.15f && rig.swingArc < 0.90f) {
    float base = 0.35f + 0.55f * rig.swingArc;
    for (int i = 1; i <= 5; ++i) {
      Vec2 q = grip + core::fromAngle(a - 0.22f * static_cast<float>(i)) *
                           (14.f + 1.4f * static_cast<float>(i));
      float al = base * (1.f - 0.13f * static_cast<float>(i));
      gfx::rect(rxi(q.x), rxi(q.y), 2, 2, gfx::fade(pal::kUiText, al));
    }
  }
  Vec2 tip = grip + dir * 18.f;
  gfx::line(rxi(grip.x), rxi(grip.y), rxi(tip.x), rxi(tip.y), 4, pal::kInk);
  gfx::line(rxi(grip.x), rxi(grip.y), rxi(tip.x), rxi(tip.y), 2, pal::kWood3);
  gfx::line(rxi(grip.x), rxi(grip.y) - 1, rxi(tip.x), rxi(tip.y) - 1, 1,
            pal::kWood5);
  Vec2 b1 = grip + dir * 5.f, b2 = grip + dir * 12.f;
  gfx::rect(rxi(b1.x), rxi(b1.y), 2, 1, pal::kWood0);
  gfx::rect(rxi(b2.x), rxi(b2.y), 2, 1, pal::kWood0);
  drawBlade(rxi(tip.x) - 4, rxi(tip.y) - 3, dir.x >= 0.f, lt);
}

}  // namespace

void drawActorSkeleton(const DrawCtx& c) {
  if (!c.ses || !c.cam || !c.fx) return;
  const core::Player& pl = c.ses->player;
  phys::ActorRig fallback;
  const phys::ActorRig* rig = &c.fx->actor;
  if (!rig->init) { fallback.reset(pl.pos); rig = &fallback; }
  ActorLight lt = computeActorLight(c);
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
  bool behind = rig->lookDir.y >= -0.25f;
  if (behind) drawScarf(c, *rig);
  drawLegs(c, *rig, lt);
  drawTorso(c, *rig, lt);
  drawArms(c, *rig, lt);
  if (!behind) drawScarf(c, *rig);
  drawHead(c, *rig, lt);
  drawAxe(c, *rig, lt);
}

}  // namespace rnd end
