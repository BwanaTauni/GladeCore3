// humanoid_rig.cpp — состояния духа (стойка, бег, удар, отбрасывание), хвост
// тумана и сборка скелета; позы и кости живут в humanoid_pose.cpp.
#include "humanoid_rig.hpp"

#include <cmath>

#include "humanoid_pose.hpp"

namespace phys {

namespace {

constexpr double kStrikeDur = 0.56;
constexpr double kGrounded = 1.6;

// Пружина с демпфером: скорость направлена к цели.
Vec2 dampTo(Vec2 cur, Vec2 target, double rate, double dt) {
  return cur + (target - cur) * (1.0 - std::exp(-rate * dt));
}

// Хвост тумана: четыре звена тянутся за тазом, колышутся ветром и волной.
void stepTail(HumanoidRig& r, const Wind& wind, double dt, double time) {
  double s = r.scale;
  double seg = kTailSeg * s;
  r.tail[0] = r.pelvis + Vec2{-r.face * 9.0 * s, 2.0 * s};
  for (int i = 1; i < HumanoidRig::kTailSegs; ++i) {
    Vec2 prev = r.tail[i - 1];
    Vec2 d = r.tail[i] - prev;
    double l = len(d);
    Vec2 dir = l > 1e-6 ? d * (1.0 / l) : Vec2{-r.face, 0.3};
    Vec2 rest = prev + dir * seg;
    double wt = time * 2.6 + 0.5;
    Vec2 wave{std::sin(wt - i * 1.1) * 8.0 * s,
              std::cos(wt * 0.8 - i * 1.3) * 5.0 * s};
    Vec2 drift = wind.vec * (0.05 * i) + wave + Vec2{-r.face * 6.0 * s, 0.0};
    Vec2 p = dampTo(r.tail[i] + drift * dt, rest, 10.0, dt);
    Vec2 nd = p - prev;
    double nl = len(nd);
    r.tail[i] = nl > 1e-6 ? prev + nd * (seg / nl) : rest;
  }
}

void stepRun(HumanoidRig& r, double dt, Pose& p) {
  r.pos.x += r.face * r.runSpeed * dt;
  if (r.pos.x > r.runMaxX) { r.pos.x = r.runMaxX; r.face = -1.0; }
  if (r.pos.x < r.runMinX) { r.pos.x = r.runMinX; r.face = 1.0; }
  r.gait += dt * (6.0 + r.runSpeed * 0.026);
  r.vel = Vec2{r.face * r.runSpeed, 0.0};
  p = poseRun(r.gait);
}

// Отскок от земли: гасим вертикаль, трение по горизонтали, кувырк затухает.
void bounceGround(HumanoidRig& r, double dt) {
  if (r.knockVel.y > 85.0) {
    r.knockVel.y = -r.knockVel.y * 0.42;
    r.knockVel.x *= 0.70;
    r.knockSpin *= -0.55;
  } else {
    r.knockVel.y = 0.0;
    r.knockVel.x *= std::exp(-5.5 * dt);
    r.knockSpin *= std::exp(-6.5 * dt);
  }
}

void stepKnock(HumanoidRig& r, double dt, Pose& p, double time) {
  r.knockVel.y += 1500.0 * dt;
  r.pos = r.pos + r.knockVel * dt;
  r.bodyAngle += r.knockSpin * dt;
  bool ground = r.pos.y >= 0.0;
  if (ground) {
    r.pos.y = 0.0;
    bounceGround(r, dt);
  }
  if (r.pos.x < r.boundMinX) { r.pos.x = r.boundMinX; r.knockVel.x *= -0.4; }
  if (r.pos.x > r.boundMaxX) { r.pos.x = r.boundMaxX; r.knockVel.x *= -0.4; }
  bool low = std::fabs(r.knockVel.x) < 32.0 && std::fabs(r.knockSpin) < 1.3;
  if (ground && low) {
    r.settledT += dt;
    r.bodyAngle = lerpd(r.bodyAngle, 0.0, 1.0 - std::exp(-9.0 * dt));
  } else {
    r.settledT = 0.0;
  }
  if (r.settledT > 0.5 && std::fabs(r.bodyAngle) < 0.08) {
    r.bodyAngle = 0.0;
    r.knockVel = Vec2{0.0, 0.0};
    r.knockSpin = 0.0;
    r.setState(RIG_IDLE);
  }
  p = poseTumble(time);
}

}  // namespace

void HumanoidRig::reset(Vec2 startPos) {
  pos = startPos;
  vel = Vec2{0.0, 0.0};
  face = 1.0;
  state = RIG_IDLE;
  stateT = 0.0;
  idleT = 0.0;
  gait = 0.0;
  bodyAngle = 0.0;
  knockVel = Vec2{0.0, 0.0};
  knockSpin = 0.0;
  strikeU = 0.0;
  strikeArc = 0.0;
  strikeHit = false;
  stepL = stepR = false;
  plantedL = plantedR = false;
  hitFired = false;
  settledT = 0.0;
  Pose p = poseIdle(0.0);
  worldJoint(*this, p);
  for (int i = 0; i < kTailSegs; ++i)
    tail[i] = pos + Vec2{-(9.0 + kTailSeg * i) * scale, (2.0 + i) * scale};
  stepTail(*this, Wind{}, 0.0001, 0.0);
  fillBones(*this);
}

void HumanoidRig::setState(int s) {
  state = s;
  stateT = 0.0;
  hitFired = false;
  strikeHit = false;
  if (s == RIG_STRIKE) { strikeU = 0.0; strikeArc = 0.0; }
  if (s != RIG_RUN) vel = Vec2{0.0, 0.0};
  if (s != RIG_KNOCKBACK) {
    bodyAngle = 0.0;
    knockVel = Vec2{0.0, 0.0};
    knockSpin = 0.0;
    settledT = 0.0;
  }
}

void HumanoidRig::applyKnockback(Vec2 dir, double force) {
  Vec2 d = norm(dir);
  if (len(d) < 0.5) d = Vec2{0.0, -1.0};
  state = RIG_KNOCKBACK;
  stateT = 0.0;
  hitFired = true;
  strikeHit = false;
  vel = Vec2{0.0, 0.0};
  knockVel = d * force + Vec2{0.0, -force * 0.85};
  double spin = clampd(force * 0.0045, 0.8, 6.5);
  knockSpin = d.x >= 0.0 ? spin : -spin;
  if (std::fabs(d.x) < 0.15) knockSpin = spin * face;
  pos.y = std::min(pos.y, -1.0);
  settledT = 0.0;
}

void HumanoidRig::update(double dt, const Wind& wind, double time) {
  dt = clampd(dt, 0.0001, 0.05);
  stateT += dt;
  idleT += dt;
  stepL = stepR = false;
  strikeHit = false;
  Pose p;
  if (state == RIG_RUN) {
    stepRun(*this, dt, p);
  } else if (state == RIG_STRIKE) {
    strikeU = clampd(stateT / kStrikeDur, 0.0, 1.0);
    double arc = 0.0;
    p = poseStrike(strikeU, arc);
    strikeArc = arc;
    if (!hitFired && strikeU >= 0.55) { hitFired = true; strikeHit = true; }
    if (stateT >= kStrikeDur) setState(RIG_IDLE);
  } else if (state == RIG_KNOCKBACK) {
    stepKnock(*this, dt, p, time);
  } else {
    p = poseIdle(idleT);
  }
  worldJoint(*this, p);
  rotateBody(*this);
  stepTail(*this, wind, dt, time);
  fillBones(*this);
  detectSteps(*this);
}

}  // namespace phys // end
