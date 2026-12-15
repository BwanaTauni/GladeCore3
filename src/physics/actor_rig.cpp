// actor_rig.cpp — пружины наклона/дыхания, походка, замах и шарф персонажа.
#include "actor_rig.hpp"

#include <cmath>

namespace phys {

using core::Vec2;

namespace {

constexpr float kTau = 6.2831853f;
constexpr float kHalfPi = 1.5707963f;
constexpr float kScarfMax = 2.1f;

float smooth01(float t) {
  t = core::clampf(t, 0.f, 1.f);
  return t * t * (3.f - 2.f * t);
}

// Пружина с демпфером (полуявный Эйлер): a = k*(target - x) - d*v.
void springTo(Vec2& x, Vec2& v, Vec2 target, float k, float damp, float dt) {
  Vec2 a = (target - x) * k - v * damp;
  v = v + a * dt;
  x = x + v * dt;
}

Vec2 rotate2(Vec2 v, float a) {
  float c = std::cos(a);
  float s = std::sin(a);
  return Vec2{v.x * c - v.y * s, v.x * s + v.y * c};
}

// Взгляд: к прицелу, если он дальше 2 px, иначе по лицу игрока; темп 16.
void turnLook(ActorRig& r, const core::Player& pl, Vec2 aimWorld, float dt) {
  Vec2 toAim = aimWorld - pl.pos;
  Vec2 target = core::len(toAim) > 2.f ? core::norm(toAim)
                                       : core::norm(pl.facing);
  if (core::len(target) < 1e-4f) target = Vec2{0.f, -1.f};
  r.lookDir = core::damp(r.lookDir, target, 16.f, dt);
  float l = core::len(r.lookDir);
  r.lookDir = l > 1e-4f ? r.lookDir * (1.f / l) : target;
}

// Наклон, отдача, дыхание и походка: всё, что живёт пружинами.
void stepBody(ActorRig& r, const core::Player& pl, float dt) {
  Vec2 leanTarget = core::clampBox(pl.vel * 0.022f + r.accel * 0.0025f,
                                   -3.2f, -2.5f, 3.2f, 2.5f);
  springTo(r.lean, r.leanVel, leanTarget, 95.f, 11.f, dt);
  springTo(r.recoil, r.recoilVel, Vec2{0.f, 0.f}, 140.f, 12.f, dt);
  float speed = core::len(pl.vel);
  bool moving = speed > 4.f;
  float cyc = std::sin(pl.walkPhase * kTau);
  float amp = core::clampf(speed / 95.f, 0.f, 1.f);
  r.footLiftL = std::max(0.f, cyc) * 2.f * amp;
  r.footLiftR = std::max(0.f, -cyc) * 2.f * amp;
  r.plantedL = r.footLiftL < 0.15f && moving;
  r.plantedR = r.footLiftR < 0.15f && moving;
  float bobTarget = moving ? -std::fabs(cyc) * 1.4f
                           : std::sin(pl.breathT * 2.4f) * 0.35f;
  float acc = (bobTarget - r.bobY) * 120.f - r.bobVel * 12.f;
  r.bobVel += acc * dt;
  r.bobY += r.bobVel * dt;
}

// Фаза замаха: u = swingT/swingDur; угол руки и доля дуги (arc) 0..1.
void swingPose(const core::Player& pl, float& angle, float& arc) {
  float dur = pl.swingDur > 1.f ? pl.swingDur : 260.f;
  if (!pl.swinging) {
    angle = 0.f;
    arc = 0.f;
    return;
  }
  float u = core::clampf(pl.swingT / dur, 0.f, 1.f);
  if (u <= 0.25f) {
    angle = -0.35f * std::sin(u / 0.25f * kHalfPi);
    arc = 0.f;
  } else if (u <= 0.55f) {
    float k = smooth01((u - 0.25f) / 0.30f);
    angle = -0.35f + 1.35f * k;
    arc = k;
  } else {
    float k = 1.f - smooth01((u - 0.55f) / 0.45f);
    angle = k;
    arc = k;
  }
}

// Точки скелета от корня: бёдра, грудь, голова, ступни, кисти.
void stepPose(ActorRig& r, const core::Player& pl) {
  r.hip = r.pos + r.recoil;
  r.chest = r.hip + r.lean + Vec2{0.f, r.bobY};
  r.head = r.chest + r.lookDir * 0.8f;
  r.footL = Vec2{r.pos.x - 2.5f, r.pos.y - r.footLiftL};
  r.footR = Vec2{r.pos.x + 2.5f, r.pos.y - r.footLiftR};
  swingPose(pl, r.swingAngle, r.swingArc);
  Vec2 side{-r.lookDir.y, r.lookDir.x};
  Vec2 shoulder = r.chest + Vec2{0.f, 0.6f};
  Vec2 armR = side * 3.6f + r.lookDir * 1.2f;
  Vec2 armL = side * -3.6f + r.lookDir * 1.2f;
  r.handR = shoulder + rotate2(armR, r.swingAngle) +
            r.lookDir * (2.4f * r.swingArc) + r.recoil * 0.5f;
  r.handL = shoulder + armL * (1.f - 0.25f * r.swingArc) -
            r.lookDir * (1.6f * r.swingArc) + r.recoil * 0.5f;
}

// Шарф: корень пришпилен к груди, сегменты тянутся к ветру и против взгляда.
void stepScarf(ActorRig& r, const Wind& wind, float dt) {
  Vec2 pin = r.chest + Vec2{0.f, -2.0f};
  r.scarf[0] = pin;
  r.scarfVel[0] = Vec2{0.f, 0.f};
  for (int i = 1; i < ActorRig::kScarfSegs; ++i) {
    Vec2 want = wind.at(r.scarf[i], wind.time) * 0.14f - r.lookDir * 2.6f;
    r.scarfVel[i] = core::damp(r.scarfVel[i], want, 9.f, dt);
    r.scarf[i] = r.scarf[i] + r.scarfVel[i] * dt;
  }
  for (int i = 1; i < ActorRig::kScarfSegs; ++i) {
    Vec2 d = r.scarf[i] - r.scarf[i - 1];
    float l = core::len(d);
    if (l > kScarfMax) r.scarf[i] = r.scarf[i - 1] + d * (kScarfMax / l);
  }
}

}  // namespace

void ActorRig::reset(Vec2 startPos) {
  pos = startPos;
  prevVel = Vec2{0.f, 0.f};
  accel = Vec2{0.f, 0.f};
  lean = Vec2{0.f, 0.f};
  leanVel = Vec2{0.f, 0.f};
  bobY = 0.f;
  bobVel = 0.f;
  lookDir = Vec2{0.f, -1.f};
  footLiftL = 0.f;
  footLiftR = 0.f;
  plantedL = false;
  plantedR = false;
  swingAngle = 0.f;
  swingArc = 0.f;
  recoil = Vec2{0.f, 0.f};
  recoilVel = Vec2{0.f, 0.f};
  hip = startPos;
  chest = startPos;
  head = startPos + Vec2{0.f, -0.8f};
  footL = startPos + Vec2{-2.5f, 0.f};
  footR = startPos + Vec2{2.5f, 0.f};
  handL = startPos + Vec2{-3.6f, -0.6f};
  handR = startPos + Vec2{3.6f, -0.6f};
  for (int i = 0; i < kScarfSegs; ++i) {
    scarf[i] = startPos + Vec2{0.f, 1.8f} * static_cast<float>(i);
    scarfVel[i] = Vec2{0.f, 0.f};
  }
  init = true;
}

void ActorRig::update(float dt, const core::Player& pl, Vec2 aimWorld,
                      const Wind& wind) {
  if (!init) reset(pl.pos);
  dt = core::clampf(dt, 0.0001f, 0.05f);
  pos = pl.pos;
  accel = (pl.vel - prevVel) * (1.f / dt);
  prevVel = pl.vel;
  turnLook(*this, pl, aimWorld, dt);
  stepBody(*this, pl, dt);
  stepPose(*this, pl);
  stepScarf(*this, wind, dt);
}

void ActorRig::applyHitRecoil(Vec2 hitDir, float power) {
  Vec2 d = core::norm(hitDir);
  if (core::len(d) < 1e-4f) return;
  recoilVel = recoilVel - d * (36.f * power);
  for (int i = 1; i <= 2 && i < kScarfSegs; ++i)
    scarfVel[i] = scarfVel[i] - d * (18.f * power);
}

}  // namespace phys end
