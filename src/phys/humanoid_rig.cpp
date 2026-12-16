// humanoid_rig.cpp — состояния духа (стойка, бег, комбо из трёх ударов, рывок,
// отбрасывание), выпад вперёд, хвост тумана и сборка скелета из pose_library.
#include "humanoid_rig.hpp"

#include <cmath>

#include "humanoid_pose.hpp"
#include "pose_library.hpp"

namespace phys {

namespace {

constexpr double kStrikeDur = 0.46;
constexpr double kDashDur = 0.34;
constexpr double kDashVel = 1350.0;
constexpr double kLungeDrag = 9.0;
constexpr double kKnockGravity = 1500.0;
constexpr double kJoltDur = 0.04;

void stepRun(HumanoidRig& r, double dt, Pose& p) {
  r.pos.x += r.face * r.runSpeed * dt;
  if (r.pos.x > r.runMaxX) { r.pos.x = r.runMaxX; r.face = -1.0; }
  if (r.pos.x < r.runMinX) { r.pos.x = r.runMinX; r.face = 1.0; }
  r.gait += dt * (6.0 + r.runSpeed * 0.026);
  r.vel = Vec2{r.face * r.runSpeed, 0.0};
  p = keyToPose(evalRunPose(r.gait));
}

void stepStrike(HumanoidRig& r, double dt, Pose& p) {
  r.strikeU = clampd(r.stateT / kStrikeDur, 0.0, 1.0);
  KeyPose k = evalComboPose(r.comboIndex, r.strikeU);
  r.strikeArc = k.weaponArc;
  // Выпад: взрывное окно 0.22..0.38 — передняя нога втыкается, задняя толкает.
  if (r.strikeU >= 0.22 && r.strikeU < 0.38)
    r.lungeVel += (r.comboIndex == 2 ? 5200.0 : 2600.0) * dt;
  r.lungeVel *= std::exp(-kLungeDrag * dt);
  r.pos.x += r.face * r.lungeVel * dt;
  r.pos.x = clampd(r.pos.x, r.boundMinX, r.boundMaxX);
  if (!r.hitFired && r.strikeU >= 0.38) {
    r.hitFired = true; r.strikeHit = true; r.hitJolt = kJoltDur;
  }
  if (r.strikeU >= 1.0) {
    if (r.comboQueue > 0.0 && r.comboIndex < 2) {
      r.comboQueue = 0.0;
      r.comboIndex += 1;
      r.stateT = 0.0; r.strikeU = 0.0; r.strikeArc = 0.0;
      r.hitFired = false; r.strikeHit = false;
      r.slashEmit = 0.0; r.arcPrevValid = false;
    } else {
      r.comboQueue = 0.0;
      r.comboIndex = 0;
      r.setState(RIG_IDLE);
    }
  }
  p = keyToPose(k);
}

void stepDash(HumanoidRig& r, double dt, Pose& p) {
  r.dashU = clampd(r.stateT / kDashDur, 0.0, 1.0);
  double v = kDashVel * (1.0 - r.dashU) * (1.0 - r.dashU);
  r.pos.x = clampd(r.pos.x + r.face * v * dt, r.boundMinX, r.boundMaxX);
  r.vel = Vec2{r.face * v, 0.0};
  if (r.dashU >= 1.0) {
    r.setState(RIG_IDLE);
    r.face = 1.0;
  }
  p = keyToPose(evalDashPose(r.dashU));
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
  r.knockU = r.knockTotal > 1e-6 ? clampd(r.stateT / r.knockTotal, 0.0, 1.0)
                                 : 1.0;
  double grav = r.pos.y < 0.0 ? kKnockGravity * 1.0 : kKnockGravity;
  r.knockVel.y += grav * dt;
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
    r.knockU = 1.0;
    r.setState(RIG_IDLE);
  }
  KeyPose k = evalKnockbackPose(r.knockU, ground);
  k.pelvisOffset = k.pelvisOffset + Vec2{std::sin(time * 9.0) * 3.0, 0.0};
  double keep = r.bodyAngle;
  p = keyToPose(k);
  r.bodyAngle = keep;
}

}  // namespace

void HumanoidRig::reset(Vec2 startPos) {
  pos = startPos; vel = Vec2{0.0, 0.0}; face = 1.0;
  state = RIG_IDLE; stateT = 0.0; idleT = 0.0; gait = 0.0;
  bodyAngle = 0.0; knockVel = Vec2{0.0, 0.0}; knockSpin = 0.0;
  strikeU = 0.0; strikeArc = 0.0; comboIndex = 0; comboQueue = 0.0;
  dashU = 0.0; lungeVel = 0.0; knockU = 0.0; knockTotal = 0.0;
  strikeHit = false; stepL = stepR = false; plantedL = plantedR = false;
  hitFired = false; settledT = 0.0;
  hitJolt = 0.0; slashEmit = 0.0; arcPrevValid = false;
  returning = false; returnT = 0.0; returnFromX = homeX;
  Pose p = keyToPose(evalIdlePose(0.0));
  worldJoint(*this, p);
  for (int i = 0; i < kTailSegs; ++i)
    tail[i] = pos + Vec2{-(9.0 + kTailSeg * i) * scale, (2.0 + i) * scale};
  tailStep(*this, Wind{}, 0.0001, 0.0);
  fillBones(*this);
}

void HumanoidRig::setState(int s) {
  int prev = state;
  state = s;
  stateT = 0.0;
  hitFired = false;
  strikeHit = false;
  lungeVel = 0.0;
  // После бега, удара, рывка или полёта — плавно вернуться в домашнюю стойку.
  if (s == RIG_IDLE && (prev == RIG_RUN || prev == RIG_STRIKE ||
                        prev == RIG_DASH || prev == RIG_KNOCKBACK)) {
    returnFromX = pos.x;
    returnT = 0.0;
    returning = true;
    pos.y = groundY;
    face = 1.0;
    idleT = 0.0;
  }
  if (s == RIG_STRIKE) {
    if (prev != RIG_STRIKE) comboIndex = 0;
    strikeU = 0.0;
    strikeArc = 0.0;
    slashEmit = 0.0;
    arcPrevValid = false;
  }
  if (s == RIG_DASH) dashU = 0.0;
  if (s != RIG_RUN) vel = Vec2{0.0, 0.0};
  if (s != RIG_KNOCKBACK) {
    bodyAngle = 0.0;
    knockVel = Vec2{0.0, 0.0};
    knockSpin = 0.0;
    settledT = 0.0;
  }
}

void HumanoidRig::requestStrike() {
  if (state == RIG_STRIKE) {
    comboQueue = 0.30;
    return;
  }
  if (state == RIG_KNOCKBACK) return;
  comboIndex = 0;
  setState(RIG_STRIKE);
}

void HumanoidRig::startDash() {
  if (state == RIG_KNOCKBACK) return;
  setState(RIG_DASH);
}

void HumanoidRig::applyKnockback(Vec2 dir, double force) {
  Vec2 d = norm(dir);
  if (len(d) < 0.5) d = Vec2{0.0, -1.0};
  state = RIG_KNOCKBACK;
  stateT = 0.0;
  hitFired = true;
  strikeHit = false;
  comboQueue = 0.0;
  lungeVel = 0.0;
  vel = Vec2{0.0, 0.0};
  knockVel = d * force + Vec2{0.0, -force * 0.85};
  double spin = clampd(force * 0.0045, 0.8, 6.5);
  knockSpin = d.x >= 0.0 ? spin : -spin;
  if (std::fabs(d.x) < 0.15) knockSpin = spin * face;
  pos.y = std::min(pos.y, -1.0);
  settledT = 0.0;
  knockU = 0.0;
  // Оценка полёта: время до приземления плюс скольжение и вставание.
  double vy = std::fabs(knockVel.y);
  knockTotal = clampd(vy / kKnockGravity * 1.6 + 0.85, 1.1, 3.2);
}

void HumanoidRig::update(double dt, const Wind& wind, double time) {
  dt = clampd(dt, 0.0001, 0.05);
  stateT += dt;
  idleT += dt;
  stepHomeReturn(dt);
  stepL = stepR = false;
  strikeHit = false;
  if (state != RIG_STRIKE && state != RIG_DASH) lungeVel = 0.0;
  Pose p;
  if (state == RIG_RUN) {
    stepRun(*this, dt, p);
  } else if (state == RIG_STRIKE) {
    stepStrike(*this, dt, p);
  } else if (state == RIG_DASH) {
    stepDash(*this, dt, p);
  } else if (state == RIG_KNOCKBACK) {
    stepKnock(*this, dt, p, time);
  } else {
    p = keyToPose(evalIdlePose(idleT));
  }
  worldJoint(*this, p);
  if (state == RIG_IDLE) {  // обе стопы на groundY: чистая боевая стойка
    footL.y = groundY; footR.y = groundY;
    ankleL.y = groundY - kAnkleH * scale;
    ankleR.y = ankleL.y;
  }
  if (hitJolt > 0.0) {  // микро-отдача кисти и плеча: ноги на земле
    double k = (hitJolt / kJoltDur) * scale;
    Vec2 off{-face * 5.5 * k, 1.5 * k};
    shoulderR = shoulderR + off;
    elbowR = elbowR + off * 0.85;
    handR = handR + off * 0.85;
    hitJolt = std::max(0.0, hitJolt - dt);
  }
  rotateBody(*this);
  tailStep(*this, wind, dt, time);
  fillBones(*this);
  detectSteps(*this);
}

}  // namespace phys // end
