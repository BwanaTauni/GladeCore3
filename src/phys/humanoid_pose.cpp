// humanoid_pose.cpp — позы духа (стойка, широкий бег, трёхфазный удар, кувырк),
// сборка мировых суставов, костей и признаков постановки ступней.
#include "humanoid_pose.hpp"

#include <cmath>

namespace phys {

namespace {

constexpr double kPi = 3.141592653589793;

// Пружина с демпфером: скорость направлена к цели.
Vec2 dampTo(Vec2 cur, Vec2 target, double rate, double dt) {
  return cur + (target - cur) * (1.0 - std::exp(-rate * dt));
}

Vec2 armPoint(double ang, double reach) {
  return Vec2{std::cos(ang) * reach, std::sin(ang) * reach};
}

double angOf(Vec2 d) { return std::atan2(d.y, d.x); }

// Колено: изгиб вперёд (+x в локальных осях), длина бедра фиксирована.
Vec2 kneeAt(Vec2 hip, Vec2 ankle, double thigh) {
  Vec2 d = ankle - hip;
  double l = len(d);
  Vec2 n = l > 1e-6 ? d * (1.0 / l) : Vec2{0.0, 1.0};
  double half = clampd(l * 0.5, 0.0, thigh * 0.98);
  double b = std::sqrt(std::max(0.0, thigh * thigh - half * half));
  return (hip + ankle) * 0.5 + Vec2{n.y, -n.x} * b;
}

// Локоть: сгиб наружу-назад от оси плечо—кисть.
Vec2 elbowAt(Vec2 sh, Vec2 hand, double upper) {
  Vec2 d = hand - sh;
  double l = len(d);
  Vec2 n = l > 1e-6 ? d * (1.0 / l) : Vec2{0.0, 1.0};
  double half = clampd(l * 0.5, 0.0, upper * 0.98);
  double b = std::sqrt(std::max(0.0, upper * upper - half * half));
  return sh + d * 0.5 + Vec2{-n.y, n.x} * b;
}

}  // namespace

// Стойка: дыхание, перенос веса между ногами, охрана рук.
Pose poseIdle(double t) {
  Pose p;
  double br = std::sin(t * 1.9);
  double sw = std::sin(t * 1.13);
  p.hip = Vec2{1.6 * sw, -(kHipH - 4.0) + 1.0 * br};
  p.chest = p.hip + Vec2{1.2 + 0.8 * sw, -kSpine + 0.8 * br};
  p.neck = p.chest + Vec2{0.8, -kNeck};
  p.head = p.neck + Vec2{1.0 + 0.6 * std::sin(t * 1.13 + 1.0),
                         -kHeadUp - 0.6 * br};
  p.footL = Vec2{-10.0 - 0.8 * sw, 0.0};
  p.footR = Vec2{9.0 + 0.6 * sw, 0.0};
  p.handL = armPoint(1.32 + 0.08 * std::sin(t * 1.6 + 0.5), 54.0);
  p.handR = armPoint(1.28 + 0.09 * std::sin(t * 1.6 + 2.1), 54.0);
  return p;
}

// Бег: широкий шаг с подъёмом ступни, наклон вперёд, встречный мах рук.
Pose poseRun(double g) {
  Pose p;
  double s = std::sin(g);
  double bob = 4.0 * std::fabs(s);
  p.hip = Vec2{0.0, -(kHipH - 9.0) - bob};
  p.chest = p.hip + Vec2{13.0, -kSpine + 1.0};
  p.neck = p.chest + Vec2{3.0, -kNeck + 1.0};
  p.head = p.neck + Vec2{2.5, -kHeadUp};
  p.footL = Vec2{std::sin(g + kPi) * 44.0,
                 -std::max(0.0, std::cos(g + kPi)) * 22.0};
  p.footR = Vec2{std::sin(g) * 44.0, -std::max(0.0, std::cos(g)) * 22.0};
  p.handL = armPoint(1.45 - 0.55 * s, 48.0);
  p.handR = armPoint(1.45 + 0.55 * s, 48.0);
  return p;
}

// Удар: замах (0..0.32) -> хлёсткий косой взмах (0.32..0.55) -> откат.
Pose poseStrike(double u, double& arc) {
  double ang = 1.30, leanx = 2.0, crouch = 0.0, reach = 54.0;
  arc = 0.0;
  if (u < 0.32) {
    double k = smooth01(u / 0.32);
    ang = lerpd(1.30, -2.05, k);
    leanx = lerpd(2.0, -4.0, k);
    crouch = 5.0 * k;
    reach = lerpd(54.0, 50.0, k);
  } else if (u < 0.55) {
    double k = smooth01((u - 0.32) / 0.23);
    ang = lerpd(-2.05, 0.62, k);
    leanx = lerpd(-4.0, 14.0, k);
    crouch = lerpd(5.0, -2.0, k);
    reach = lerpd(50.0, 64.0, k);
    arc = k;
  } else {
    double k = smooth01((u - 0.55) / 0.45);
    ang = lerpd(0.62, 1.30, k);
    leanx = lerpd(14.0, 2.0, k);
    crouch = lerpd(-2.0, 0.0, k);
    reach = lerpd(64.0, 54.0, k);
  }
  Pose p;
  p.hip = Vec2{-0.25 * leanx, -(kHipH - 4.0) + 0.6 * crouch};
  p.chest = p.hip + Vec2{leanx, -kSpine};
  p.neck = p.chest + Vec2{0.5 + 0.15 * leanx, -kNeck};
  p.head = p.neck + Vec2{0.8 + 0.25 * leanx, -kHeadUp};
  double step = std::max(0.0, leanx);
  p.footR = Vec2{12.0 + 0.5 * step, 0.0};
  p.footL = Vec2{-11.0 - 0.2 * step, 0.0};
  p.handL = armPoint(0.95 - 0.4 * (step / 14.0), 44.0);
  p.handR = armPoint(ang, reach);
  return p;
}

// Кувырк: обмякшее тело в полёте, конечности разбросаны.
Pose poseTumble(double t) {
  Pose p;
  p.hip = Vec2{0.0, -(kHipH - 4.0)};
  p.chest = p.hip + Vec2{-6.0, -kSpine};
  p.neck = p.chest + Vec2{-2.0, -kNeck};
  p.head = p.neck + Vec2{-2.0, -kHeadUp};
  p.handL = armPoint(2.6 + 0.22 * std::sin(t * 9.0), 52.0);
  p.handR = armPoint(-0.4 + 0.25 * std::sin(t * 8.0 + 1.0), 50.0);
  p.footL = Vec2{-24.0 + 5.0 * std::sin(t * 7.0),
                 -26.0 + 6.0 * std::sin(t * 7.0 + 1.0)};
  p.footR = Vec2{14.0 + 5.0 * std::sin(t * 8.0 + 2.0),
                 -14.0 + 5.0 * std::sin(t * 8.0)};
  return p;
}

// Хвост тумана: четыре звена тянутся за тазом, колышутся ветром и волной.
void tailStep(HumanoidRig& r, const Wind& wind, double dt, double time) {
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

void worldJoint(HumanoidRig& r, const Pose& p) {
  double s = r.scale, f = r.face;
  auto W = [&](Vec2 v) { return r.pos + Vec2{f * v.x * s, v.y * s}; };
  r.pelvis = W(p.hip);
  r.chest = W(p.chest);
  r.neck = W(p.neck);
  r.head = W(p.head);
  r.headTip = r.head + Vec2{0.0, -22.0 * s};
  Vec2 torso = norm(r.pelvis - r.chest);
  Vec2 perp{torso.y, -torso.x};
  r.shoulderR = r.chest + perp * (kShoulderHalf * s) +
                torso * (kShoulderDrop * s);
  r.shoulderL = r.chest - perp * (kShoulderHalf * s) +
                torso * (kShoulderDrop * s);
  r.handR = r.shoulderR + Vec2{f * p.handR.x * s, p.handR.y * s};
  r.handL = r.shoulderL + Vec2{f * p.handL.x * s, p.handL.y * s};
  r.elbowR = elbowAt(r.shoulderR, r.handR, kUpperArm * s);
  r.elbowL = elbowAt(r.shoulderL, r.handL, kUpperArm * s);
  r.hipR = r.pelvis + perp * (kHipHalf * s);
  r.hipL = r.pelvis - perp * (kHipHalf * s);
  r.footR = W(p.footR);
  r.footL = W(p.footL);
  r.ankleR = r.footR + Vec2{0.0, -kAnkleH * s};
  r.ankleL = r.footL + Vec2{0.0, -kAnkleH * s};
  r.kneeR = kneeAt(r.hipR, r.ankleR, kThigh * s);
  r.kneeL = kneeAt(r.hipL, r.ankleL, kThigh * s);
}

void rotateBody(HumanoidRig& r) {
  if (std::fabs(r.bodyAngle) < 1e-9) return;
  Vec2 piv = r.pelvis;
  Vec2* pts[] = {&r.chest, &r.neck, &r.head, &r.headTip, &r.shoulderL,
                 &r.shoulderR, &r.elbowL, &r.elbowR, &r.handL, &r.handR,
                 &r.hipL, &r.hipR, &r.kneeL, &r.kneeR, &r.ankleL, &r.ankleR,
                 &r.footL, &r.footR, &r.tail[1], &r.tail[2], &r.tail[3]};
  for (Vec2* v : pts) *v = piv + rotate(*v - piv, r.bodyAngle);
}

void fillBones(HumanoidRig& r) {
  Vec2 d = norm(r.pelvis - r.chest);
  double ta = std::atan2(-d.x, d.y);
  r.bones[HumanoidRig::B_PELVIS] = Bone{r.pelvis, ta};
  r.bones[HumanoidRig::B_CHEST] = Bone{r.chest, ta};
  r.bones[HumanoidRig::B_NECK] = Bone{r.neck, ta};
  r.bones[HumanoidRig::B_HEAD] = Bone{r.head, ta * 0.5};
  r.bones[HumanoidRig::B_UARM_L] = Bone{r.shoulderL,
                                        angOf(r.elbowL - r.shoulderL)};
  r.bones[HumanoidRig::B_UARM_R] = Bone{r.shoulderR,
                                        angOf(r.elbowR - r.shoulderR)};
  r.bones[HumanoidRig::B_FARM_L] = Bone{r.elbowL, angOf(r.handL - r.elbowL)};
  r.bones[HumanoidRig::B_FARM_R] = Bone{r.elbowR, angOf(r.handR - r.elbowR)};
  r.bones[HumanoidRig::B_THIGH_L] = Bone{r.hipL, angOf(r.kneeL - r.hipL)};
  r.bones[HumanoidRig::B_THIGH_R] = Bone{r.hipR, angOf(r.kneeR - r.hipR)};
  r.bones[HumanoidRig::B_SHIN_L] = Bone{r.kneeL, angOf(r.ankleL - r.kneeL)};
  r.bones[HumanoidRig::B_SHIN_R] = Bone{r.kneeR, angOf(r.ankleR - r.kneeR)};
  for (int i = 0; i < HumanoidRig::kTailSegs; ++i) {
    Vec2 a = r.tail[i];
    Vec2 b = i + 1 < HumanoidRig::kTailSegs
                 ? r.tail[i + 1]
                 : r.tail[i] + (r.tail[i] - r.tail[i - 1]);
    r.bones[HumanoidRig::B_TAIL0 + i] = Bone{a, angOf(b - a)};
  }
}

void detectSteps(HumanoidRig& r) {
  if (r.state == RIG_KNOCKBACK) return;
  double gy = r.pos.y - 1.6 * r.scale;
  bool pl = r.footL.y >= gy;
  bool pr = r.footR.y >= gy;
  if (pl && !r.plantedL) r.stepL = true;
  if (pr && !r.plantedR) r.stepR = true;
  r.plantedL = pl;
  r.plantedR = pr;
}

}  // namespace phys // end
