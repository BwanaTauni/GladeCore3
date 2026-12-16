// actor_rig.cpp — сборка скелета героя из поз: стойка, бег, удар и плащ 7 сегментов.
#include "actor_rig.hpp"

#include <cmath>

#include "actor_pose.hpp"

namespace phys {

using core::Vec2;

namespace {

constexpr float kPi = 3.1415927f;
constexpr float kPxPerUnit = 3.f;      // 1 логический px мира = 3 px буфера FHD
constexpr float kCapeSeg = 12.f / kPxPerUnit;  // сегмент плаща: 12 px * scale
constexpr float kDraft = 10.f;         // восходящая тяга тёплого воздуха (покой)
constexpr float kNominal = 95.f;       // номинальная скорость бега
constexpr float kRecoilHit = 68.f;
constexpr float kPlantLift = 0.35f;    // порог опоры ступни (в базовых единицах)

float smooth01(float t) {
  t = core::clampf(t, 0.f, 1.f);
  return t * t * (3.f - 2.f * t);
}

// Пружина с демпфером для наклона и отдачи корпуса.
void springTo(Vec2& x, Vec2& v, Vec2 target, float k, float damp, float dt) {
  Vec2 a = (target - x) * k - v * damp;
  v = v + a * dt;
  x = x + v * dt;
}

// Колено из двух костей: смещение вперёд по ходу разворота.
Vec2 kneeAt(Vec2 hip, Vec2 ankle, float thigh, float bendDir) {
  Vec2 d = ankle - hip;
  float l = core::len(d);
  Vec2 n = l > 1e-4f ? d * (1.f / l) : Vec2{0.f, 1.f};
  float half = core::clampf(l * 0.5f, 0.f, thigh * 0.98f);
  float b = std::sqrt(std::max(0.f, thigh * thigh - half * half));
  return (hip + ankle) * 0.5f + Vec2{n.y * bendDir, -n.x * bendDir} * b;
}

// Локоть: полусогнутое звено, изгиб вниз-наружу.
Vec2 elbowAt(Vec2 sh, Vec2 hand, float upper, float face) {
  Vec2 d = hand - sh;
  float l = core::len(d);
  Vec2 n = l > 1e-4f ? d * (1.f / l) : Vec2{0.f, 1.f};
  float half = core::clampf(l * 0.5f, 0.f, upper);
  float b = std::sqrt(std::max(0.f, upper * upper - half * half));
  return sh + n * half + core::norm(Vec2{face * 0.55f, 0.84f}) * b;
}

// Нога: ступня, щиколотка, колено и признак опоры на землю.
void setLeg(ActorRig& r, Vec2 pf, Vec2& foot, Vec2& ankle, Vec2& knee,
            float& lift, bool& planted, float s) {
  foot = Vec2{r.pos.x + r.face * pf.x * s, r.pos.y + pf.y * s};
  lift = -pf.y * s;
  ankle = Vec2{foot.x, foot.y - kAnkleH * s};
  knee = kneeAt(r.hip, ankle, kThigh * s, r.face);
  planted = lift < kPlantLift * s;
}

// Перенести позу в мир: зеркало по развороту, масштаб, отдача и наклон.
void applyPose(ActorRig& r, const Pose& p) {
  float s = r.scale > 0.05f ? r.scale : 0.05f;
  auto mx = [&](Vec2 v) -> Vec2 {
    return Vec2{r.pos.x + r.face * v.x * s, r.pos.y + v.y * s};
  };
  r.hip = mx(p.hip) + r.recoil;
  r.chest = mx(p.chest) + r.recoil + r.lean * 0.75f;
  r.head = mx(p.head) + r.recoil + r.lean * 0.95f;
  float sh = (kShoulderHalf + 0.6f) * s;
  r.shoulderL = r.chest + Vec2{-r.face * sh, kShoulderDown * s};
  r.shoulderR = r.chest + Vec2{r.face * sh, kShoulderDown * s};
  r.handR = r.chest + Vec2{r.face * p.handR.x * s, p.handR.y * s};
  r.handL = r.chest + Vec2{r.face * p.handL.x * s, p.handL.y * s};
  r.elbowR = elbowAt(r.shoulderR, r.handR, kArmUpper * s, r.face);
  r.elbowL = elbowAt(r.shoulderL, r.handL, kArmUpper * s, r.face);
  setLeg(r, p.footR, r.footR, r.ankleR, r.kneeR, r.footLiftR, r.plantedR, s);
  setLeg(r, p.footL, r.footL, r.ankleL, r.kneeL, r.footLiftL, r.plantedL, s);
  r.swingAngle = r.face > 0.f ? p.swing : kPi - p.swing;
}

// Плащ: 7 сегментов по 12*scale; инерция, волна ветра и восходящая тяга.
void stepCape(ActorRig& r, const Wind& wind, float dt) {
  float s = r.scale > 0.05f ? r.scale : 0.05f;
  float seg = kCapeSeg * s;
  r.cape[0] = r.chest + Vec2{-r.face * 2.2f * s, kCapePin * s};
  r.capeVel[0] = Vec2{0.f, 0.f};
  float t = wind.time;
  float draft = kDraft + 0.2f * core::len(r.prevVel);  // бег поднимает плащ
  float waveAmp = 2.6f + 0.03f * core::len(r.prevVel);
  for (int i = 1; i < ActorRig::kCapeSegs; ++i) {
    float fi = static_cast<float>(i) / static_cast<float>(ActorRig::kCapeSegs - 1);
    Vec2 w = wind.at(r.cape[i], wind.time) * (0.22f + 0.35f * fi);
    Vec2 wave{std::sin(t * 3.4f - fi * 4.2f) * waveAmp * fi, 0.f};
    Vec2 want = w + wave - r.prevVel * (0.42f + 0.25f * fi) +
                Vec2{-r.face * 5.f * fi * s, -draft * fi * s};
    r.capeVel[i] = core::damp(r.capeVel[i], want, 9.f, dt);
    r.cape[i] = r.cape[i] + r.capeVel[i] * dt;
  }
  for (int i = 1; i < ActorRig::kCapeSegs; ++i) {
    Vec2 d = r.cape[i] - r.cape[i - 1];
    float l = core::len(d);
    Vec2 dir = l > 1e-4f ? d * (1.f / l) : Vec2{0.f, 1.f};
    r.cape[i] = r.cape[i - 1] + dir * seg;
  }
}

// Шаг режимов: стойка -> бег -> замах, веса плавно подмешиваются.
void stepPoseModes(ActorRig& r, const core::Player& pl, float amp, bool moving,
                   float dt, Pose& out) {
  r.state = pl.swinging ? 2 : (moving ? 1 : 0);
  r.runK = core::clampf(r.runK + (moving ? 1.f : -1.f) * dt * 7.f, 0.f, 1.f);
  r.chopK = core::clampf(r.chopK + (pl.swinging ? 1.f : -1.f) * dt * 9.f,
                         0.f, 1.f);
  r.idleT += dt;
  if (moving) r.gait += core::len(pl.vel) * dt * 0.055f;
  Pose pi, pr;
  poseIdle(r.idleT, pi);
  poseRun(r.gait, amp, pr);
  out = blendPose(pi, pr, r.runK);
  if (r.chopK > 0.001f) {
    float dur = pl.swingDur > 1.f ? pl.swingDur : 260.f;
    float u = pl.swinging ? core::clampf(pl.swingT / dur, 0.f, 1.f) : 1.f;
    r.swingArc = u > 0.28f && u < 0.58f ? smooth01((u - 0.28f) / 0.30f) : 0.f;
    Pose pc;
    poseChop(u, pc);
    out = blendPose(out, pc, r.chopK);
  } else {
    r.swingArc = 0.f;
  }
}

// Взгляд и разворот 3/4: к прицелу, иначе по лицу игрока.
void turnLook(ActorRig& r, const core::Player& pl, Vec2 aimWorld, float dt) {
  Vec2 toAim = aimWorld - pl.pos;
  Vec2 want = core::len(toAim) > 2.f ? core::norm(toAim) : core::norm(pl.facing);
  if (core::len(want) < 1e-4f) want = Vec2{0.f, -1.f};
  r.lookDir = core::damp(r.lookDir, want, 16.f, dt);
  float ll = core::len(r.lookDir);
  r.lookDir = ll > 1e-4f ? r.lookDir * (1.f / ll) : want;
  float fx = std::fabs(pl.facing.x) > 0.25f ? pl.facing.x : r.lookDir.x;
  if (fx > 0.2f) r.face = 1.f;
  else if (fx < -0.2f) r.face = -1.f;
}

// Суставы покоя: поза стойки, плащ свисает по диагонали от воротника.
void resetJoints(ActorRig& r, Vec2 startPos) {
  float s = r.scale > 0.05f ? r.scale : 0.05f;
  Pose p;
  poseIdle(0.f, p);
  r.pos = startPos;
  r.face = 1.f;
  applyPose(r, p);
  float seg = kCapeSeg * s;
  Vec2 pin = r.chest + Vec2{-r.face * 2.2f * s, kCapePin * s};
  for (int i = 0; i < ActorRig::kCapeSegs; ++i) {
    float k = static_cast<float>(i);
    r.cape[i] = pin + Vec2{-r.face * seg * 0.42f * k, seg * 0.9f * k};
    r.capeVel[i] = Vec2{0.f, 0.f};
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
  idleT = 0.f;
  gait = 0.f;
  state = 0;
  runK = 0.f;
  chopK = 0.f;
  face = 1.f;
  lookDir = Vec2{0.f, -1.f};
  footLiftL = 0.f;
  footLiftR = 0.f;
  plantedL = false;
  plantedR = false;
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
  float amp = core::clampf(core::len(pl.vel) / kNominal, 0.f, 1.f);
  bool moving = core::len(pl.vel) > 2.0f;
  Vec2 leanTarget = core::clampBox(pl.vel * 0.05f + accel * 0.006f,
                                   -6.f, -3.5f, 6.f, 3.5f);
  springTo(lean, leanVel, leanTarget * (moving ? 1.f : 0.15f), 90.f, 11.f, dt);
  springTo(recoil, recoilVel, Vec2{0.f, 0.f}, 140.f, 12.f, dt);
  Pose p;
  stepPoseModes(*this, pl, amp, moving, dt, p);
  applyPose(*this, p);
  stepCape(*this, wind, dt);
}

void ActorRig::applyHitRecoil(Vec2 hitDir, float power) {
  Vec2 d = core::norm(hitDir);
  if (core::len(d) < 1e-4f) return;
  recoilVel = recoilVel - d * (kRecoilHit * power);
  for (int i = 1; i <= 3 && i < kCapeSegs; ++i)
    capeVel[i] = capeVel[i] - d * (30.f * power);
}

}  // namespace phys end
