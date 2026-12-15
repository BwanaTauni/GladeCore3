// actor_rig.cpp — пружины наклона/дыхания, походка, руки и шарф героя (~50 px).
#include "actor_rig.hpp"

#include <cmath>

namespace phys {

using core::Vec2;

namespace {

constexpr float kTau = 6.2831853f;
constexpr float kHalfPi = 1.5707963f;
constexpr float kPi = 3.1415927f;
constexpr float kSide = 4.8f;            // разнос ступней
constexpr float kStride = 7.5f;          // размах шага
constexpr float kFootLiftMax = 1.0f;     // подъём ступни (в рисунке 6 px)
constexpr float kPlantLift = 0.18f;      // порог «ступня стоит на земле»
constexpr float kHipY = -24.f;           // бёдра (пояс) над землёй
constexpr float kChestY = -18.f;         // грудь (якорь торса)
constexpr float kShoulder = 8.5f;        // полуширина плеч
constexpr float kShoulderDrop = -17.f;   // плечи выше груди (якоря рук)
constexpr float kArmReach = 10.f;        // длина руки
constexpr float kArmRestR = 1.31f;       // покой правой руки (вниз-вправо)
constexpr float kArmRestL = 1.83f;       // покой левой руки (вниз-влево)
constexpr float kScarfSeg = 4.6f;        // сегмент шарфа (~25 px хвост)
constexpr float kScarfPin = -22.f;       // воротник над грудью
constexpr float kWindup = -0.55f;        // замах назад
constexpr float kChop = 1.65f;           // широкий удар вперёд
constexpr float kRecoilHit = 68.f;       // толчок корпуса от удара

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

// Ступни: разнос 4.8, шаг 7.5; стоят, когда подъём меньше 0.18.
void updateFeet(ActorRig& r, const core::Player& pl, float dt) {
  float amp = core::clampf(core::len(pl.vel) / 95.f, 0.f, 1.f);
  float s = std::sin(pl.walkPhase * kTau) * amp;
  Vec2 tL{r.pos.x - kSide + kStride * s, r.pos.y};
  Vec2 tR{r.pos.x + kSide - kStride * s, r.pos.y};
  r.footL = core::damp(r.footL, tL, 26.f, dt);
  r.footR = core::damp(r.footR, tR, 26.f, dt);
  bool moving = core::len(pl.vel) > 4.f;
  r.plantedL = r.footLiftL < kPlantLift && moving;
  r.plantedR = r.footLiftR < kPlantLift && moving;
}

// Пружины тела: наклон, отдача, дыхание и подъём ступней по циклу шага.
void stepBody(ActorRig& r, const core::Player& pl, float dt) {
  Vec2 leanTarget = core::clampBox(pl.vel * 0.045f + r.accel * 0.005f,
                                   -6.5f, -5.0f, 6.5f, 5.0f);
  springTo(r.lean, r.leanVel, leanTarget, 95.f, 11.f, dt);
  springTo(r.recoil, r.recoilVel, Vec2{0.f, 0.f}, 140.f, 12.f, dt);
  float speed = core::len(pl.vel);
  bool moving = speed > 4.f;
  float cyc = std::sin(pl.walkPhase * kTau);
  float amp = core::clampf(speed / 95.f, 0.f, 1.f);
  r.footLiftL = std::max(0.f, cyc) * kFootLiftMax * amp;
  r.footLiftR = std::max(0.f, -cyc) * kFootLiftMax * amp;
  float bobTarget = moving ? -std::fabs(cyc) * 2.8f
                           : std::sin(pl.breathT * 2.4f) * 0.8f;
  float acc = (bobTarget - r.bobY) * 120.f - r.bobVel * 12.f;
  r.bobVel += acc * dt;
  r.bobY += r.bobVel * dt;
}

// Фаза замаха: u = swingT/swingDur; угол дуги (рад) и доля дуги 0..1.
void swingPose(const core::Player& pl, float& angle, float& arc) {
  float dur = pl.swingDur > 1.f ? pl.swingDur : 260.f;
  if (!pl.swinging) {
    angle = 0.f;
    arc = 0.f;
    return;
  }
  float u = core::clampf(pl.swingT / dur, 0.f, 1.f);
  if (u <= 0.25f) {
    angle = kWindup * std::sin(u / 0.25f * kHalfPi);
    arc = 0.f;
  } else if (u <= 0.55f) {
    float k = smooth01((u - 0.25f) / 0.30f);
    angle = kWindup + (kChop - kWindup) * k;
    arc = k;
  } else {
    float k = 1.f - smooth01((u - 0.55f) / 0.45f);
    angle = kChop * k;
    arc = k;
  }
}

// Суставы тела: бёдра, грудь, голова и ступни от земли.
void stepPose(ActorRig& r, const core::Player& pl, float dt) {
  r.hip = Vec2{r.pos.x, r.pos.y + kHipY} + r.recoil;
  r.chest = Vec2{r.pos.x, r.pos.y + kChestY} + r.recoil + r.lean +
            Vec2{0.f, r.bobY};
  r.head = r.chest + Vec2{0.f, -2.f} + r.lookDir * 1.0f;
  updateFeet(r, pl, dt);
}

// Руки из двух звеньев: плечо -> локоть -> кисть; удар зеркалится по взгляду.
void updateHandsAndSwing(ActorRig& r, const core::Player& pl) {
  float a = 0.f;
  swingPose(pl, a, r.swingArc);
  r.swingAngle = r.lookDir.x < -0.15f ? kPi - a : a;
  float dur = pl.swingDur > 1.f ? pl.swingDur : 260.f;
  float u = pl.swinging ? core::clampf(pl.swingT / dur, 0.f, 1.f) : 0.f;
  float w = pl.swinging ? smooth01(u / 0.10f) : 0.f;
  if (u > 0.55f) w *= smooth01((1.f - u) / 0.45f);
  float phiR = core::lerpf(kArmRestR, r.swingAngle, w);
  float phiL = kArmRestL + (r.swingAngle - kArmRestR) * 0.45f * w;
  Vec2 shoulder = r.chest + Vec2{0.f, kShoulderDrop};
  Vec2 shR = shoulder + Vec2{kShoulder, 0.f};
  Vec2 shL = shoulder - Vec2{kShoulder, 0.f};
  Vec2 dR = core::fromAngle(phiR);
  Vec2 dL = core::fromAngle(phiL);
  r.handR = shR + dR * kArmReach;
  r.handL = shL + dL * kArmReach;
  r.elbowR = shR + dR * (kArmReach * 0.5f) + Vec2{dR.y, -dR.x} * 1.6f;
  r.elbowL = shL + dL * (kArmReach * 0.5f) + Vec2{-dL.y, dL.x} * 1.6f;
}

// Шарф: корень на воротнике; ветер, взгляд и бег тянут хвост за героем.
void stepScarf(ActorRig& r, const Wind& wind, float dt) {
  Vec2 pin = r.chest + Vec2{0.f, kScarfPin};
  r.scarf[0] = pin;
  r.scarfVel[0] = Vec2{0.f, 0.f};
  for (int i = 1; i < ActorRig::kScarfSegs; ++i) {
    Vec2 w = wind.at(r.scarf[i], wind.time) * 0.45f;
    Vec2 want = w - r.lookDir * 14.f - r.prevVel * 0.45f;
    r.scarfVel[i] = core::damp(r.scarfVel[i], want, 10.f, dt);
    r.scarf[i] = r.scarf[i] + r.scarfVel[i] * dt;
  }
  for (int i = 1; i < ActorRig::kScarfSegs; ++i) {
    Vec2 d = r.scarf[i] - r.scarf[i - 1];
    float l = core::len(d);
    Vec2 dir = l > 1e-4f ? d * (1.f / l) : Vec2{0.f, 1.f};
    r.scarf[i] = r.scarf[i - 1] + dir * kScarfSeg;
  }
}

// Суставы покоя: вытянутые руки вниз, ступни на земле, шарф у воротника.
void resetJoints(ActorRig& r, Vec2 startPos) {
  r.hip = startPos + Vec2{0.f, kHipY};
  r.chest = startPos + Vec2{0.f, kChestY};
  r.head = startPos + Vec2{0.f, kChestY - 2.f};
  r.footL = startPos + Vec2{-kSide, 0.f};
  r.footR = startPos + Vec2{kSide, 0.f};
  Vec2 shR = startPos + Vec2{kShoulder, kChestY + kShoulderDrop};
  Vec2 shL = startPos + Vec2{-kShoulder, kChestY + kShoulderDrop};
  Vec2 dR = core::fromAngle(kArmRestR);
  Vec2 dL = core::fromAngle(kArmRestL);
  r.handR = shR + dR * kArmReach;
  r.handL = shL + dL * kArmReach;
  r.elbowR = shR + dR * (kArmReach * 0.5f);
  r.elbowL = shL + dL * (kArmReach * 0.5f);
  for (int i = 0; i < ActorRig::kScarfSegs; ++i) {
    r.scarf[i] = startPos +
                 Vec2{0.f, kChestY + kScarfPin + 1.8f * static_cast<float>(i)};
    r.scarfVel[i] = Vec2{0.f, 0.f};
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
  resetJoints(*this, startPos);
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
  stepPose(*this, pl, dt);
  updateHandsAndSwing(*this, pl);
  stepScarf(*this, wind, dt);
}

void ActorRig::applyHitRecoil(Vec2 hitDir, float power) {
  Vec2 d = core::norm(hitDir);
  if (core::len(d) < 1e-4f) return;
  recoilVel = recoilVel - d * (kRecoilHit * power);
  for (int i = 1; i <= 3 && i < kScarfSegs; ++i)
    scarfVel[i] = scarfVel[i] - d * (30.f * power);
}

}  // namespace phys end
