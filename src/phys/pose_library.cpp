// pose_library.cpp — ключевые позы духа и кривые движения: стойка из трёх фаз,
// бег из четырёх, комбо из трёх ударов, рывок, отбрасывание. Зеркало JS бит-в-бит.
#include "pose_library.hpp"

#include "pose_library_tables.hpp"

#include <cmath>

namespace phys {

namespace {

constexpr double kPi = 3.141592653589793;
constexpr int kRunKeys = 4;

// Пружина с затуханием: при z<1 колебательная, при z>=1 передемпфированная
// (cosh/sinh), чтобы структурные кости вставали без дрожи и перелёта.
double sinPart(double t, double zeta) {
  if (zeta >= 1.0) {
    double w = std::sqrt(std::max(1e-6, zeta * zeta - 1.0));
    return 0.5 * (std::exp(-(zeta - w) * t) + std::exp(-(zeta + w) * t)) +
           (zeta / (2.0 * w)) * (std::exp(-(zeta - w) * t) -
                                 std::exp(-(zeta + w) * t));
  }
  double w = std::sqrt(std::max(1e-6, 1.0 - zeta * zeta));
  return std::exp(-zeta * t) * (std::cos(w * t) +
                                (zeta / w) * std::sin(w * t));
}

KeyPose lerpKey(const KeyPose& a, const KeyPose& b, double t) {
  KeyPose k;
  k.pelvisOffset = lerp(a.pelvisOffset, b.pelvisOffset, t);
  k.torsoLean = lerpd(a.torsoLean, b.torsoLean, t);
  k.headTilt = lerpd(a.headTilt, b.headTilt, t);
  k.shoulderL = lerpd(a.shoulderL, b.shoulderL, t);
  k.shoulderR = lerpd(a.shoulderR, b.shoulderR, t);
  k.elbowL = lerpd(a.elbowL, b.elbowL, t);
  k.elbowR = lerpd(a.elbowR, b.elbowR, t);
  k.hipL = lerpd(a.hipL, b.hipL, t);
  k.hipR = lerpd(a.hipR, b.hipR, t);
  k.kneeL = lerpd(a.kneeL, b.kneeL, t);
  k.kneeR = lerpd(a.kneeR, b.kneeR, t);
  k.weaponArc = lerpd(a.weaponArc, b.weaponArc, t);
  return k;
}

// Пружинный переход 0..1 с мягким перехлёстом и точными концами.
double spring01(double f, double zeta) {
  f = clampd(f, 0.0, 1.0);
  const double span = 3.0;
  double norm = critSpring(span, zeta);
  return clampd(critSpring(f * span, zeta) / norm, 0.0, 1.0);
}

// Шкала сегмента: 0..0.22 тугая пружина-замах, 0.22..0.38 взрыв
// easeOutExpo, 0.38..1.0 фиксация низкой стойки. step 2 отрывается в прыжок.
double scalePos(int step, double u) {
  const double a = 0.22, b = 0.38;
  if (step == 2) {
    if (u < a) return easeInBack(u / a) * 0.5 + (u / a) * 0.5;
    if (u < b) return 1.0 + easeOutExpo((u - a) / (b - a));
    return 2.0 + easeOutQuint((u - b) / (1.0 - b));
  }
  if (u < a) return easeInBack(u / a) * 0.5 + (u / a) * 0.5;
  if (u < b) return 1.0 + easeOutExpo((u - a) / (b - a));
  return 2.0 + easeOutQuint((u - b) / (1.0 - b));
}

// Сегмент комбо: 4 ключа, три доли шкалы; arc — доля пройденной дуги.
KeyPose comboEval(int step, double u, double& arc) {
  const int n = 4;
  KeyRow rows[n];
  const KeyRow* src = step == 0 ? kSlashRows : (step == 1 ? kUpperRows : kSlamRows);
  for (int i = 0; i < n; ++i) rows[i] = src[i];
  double e = scalePos(step, u);
  int seg = 0;
  while (seg < n - 1 && e >= 1.0) { e -= 1.0; ++seg; }
  if (seg >= n - 1) { seg = n - 2; e = 1.0; }
  e = clampd(e, 0.0, 1.0);
  KeyPose k = lerpKey(fromRow(rows[seg]), fromRow(rows[seg + 1]), e);
  arc = clampd((u - 0.22) / (0.38 - 0.22), 0.0, 1.0);
  k.weaponArc = arc;
  return k;
}

}  // namespace

double easeInBack(double t) {
  t = clampd(t, 0.0, 1.0);
  const double c1 = 1.70158, c3 = c1 + 1.0;
  return c3 * t * t * t - c1 * t * t;
}

double easeOutExpo(double t) {
  t = clampd(t, 0.0, 1.0);
  if (t >= 1.0) return 1.0;
  return 1.0 - std::pow(2.0, -10.0 * t);
}

double easeOutQuint(double t) {
  t = clampd(t, 0.0, 1.0);
  double u = 1.0 - t;
  return 1.0 - u * u * u * u * u;
}

double critSpring(double t, double zeta) {
  if (t <= 0.0) return 0.0;
  zeta = clampd(zeta, 0.05, 1.3);
  return 1.0 - sinPart(t, zeta);
}

// Стойка: три ключа по кругу (вдох -> перенос -> охрана), склейка мягкая.
KeyPose evalIdlePose(double t) {
  const double period = 3.6;
  double ph = t * (2.0 * kPi / period);
  double seg = ph / (2.0 * kPi / 3.0);
  int i = static_cast<int>(std::floor(seg)) % 3;
  double f = seg - std::floor(seg);
  return lerpKey(fromRow(kIdleRows[i]), fromRow(kIdleRows[(i + 1) % 3]),
                 spring01(f, 1.05));
}

// Бег: четыре ключа по кругу с лёгким перехлёстом на проходе.
KeyPose evalRunPose(double cycle) {
  double seg = cycle / (2.0 * kPi) * kRunKeys;
  seg = seg - std::floor(seg / kRunKeys) * kRunKeys;
  int i = static_cast<int>(std::floor(seg)) % kRunKeys;
  double f = seg - std::floor(seg);
  double e = f < 0.5 ? easeOutQuint(f * 2.0) * 0.5
                     : 0.5 + (1.0 - easeOutQuint((1.0 - f) * 2.0)) * 0.5;
  e = clampd(e, 0.0, 1.0);
  return lerpKey(fromRow(kRunRows[i]), fromRow(kRunRows[(i + 1) % kRunKeys]), e);
}

KeyPose evalComboPose(int comboStep, double u) {
  double arc = 0.0;
  KeyPose k = comboEval(clampd(comboStep, 0, 2), clampd(u, 0.0, 1.0), arc);
  return k;
}

// Рывок: низкий брейс вперёд, задняя нога толкает, наклон 0.28..0.38.
KeyPose evalDashPose(double u) {
  const KeyRow rows[3] = {
    {0.0, 6.0, 0.30, -0.08, 2.15, 1.05, 0.70, 0.80, -0.22, 0.44, 0.38, 0.44, 0.0},
    {8.0, 5.0, 0.38, -0.14, 2.45, -2.10, 0.35, 0.35, -0.34, 0.62, 0.28, 0.38, 0.0},
    {2.0, 4.0, 0.28, -0.08, 2.05, 1.35, 0.65, 0.80, -0.20, 0.44, 0.36, 0.42, 0.0},
  };
  if (u < 0.22) return lerpKey(fromRow(rows[0]), fromRow(rows[1]),
                               easeOutExpo(u / 0.22));
  if (u < 0.72) return fromRow(rows[1]);
  return lerpKey(fromRow(rows[1]), fromRow(rows[2]),
                 easeOutQuint((u - 0.72) / 0.28));
}

// Отбрасывание: в полёте прогиб назад, скольжение низко вперёд, вставание.
KeyPose evalKnockbackPose(double u, bool grounded) {
  const KeyRow rows[3] = {
    {-4.0, -12.0, -0.30, -0.20, 2.60, -0.45, 0.40, 0.30, 0.55, -0.35, 0.70, 0.55, 0.0},
    {-2.0, 26.0, 0.34, -0.06, 2.35, 1.05, 0.55, 0.45, -0.24, 0.32, 0.62, 0.55, 0.0},
    {0.0, 12.0, 0.30, -0.04, 1.95, 1.30, 0.70, 0.95, -0.12, 0.40, 0.38, 0.46, 0.0},
  };
  KeyPose air = fromRow(rows[0]), slide = fromRow(rows[1]),
          rise = fromRow(rows[2]), stance = fromRow(kIdleRows[0]);
  (void)grounded;
  if (u < 0.42) return air;
  if (u < 0.58) return lerpKey(air, slide, easeOutExpo((u - 0.42) / 0.16));
  if (u < 0.80) return lerpKey(slide, rise, easeOutQuint((u - 0.58) / 0.22));
  return lerpKey(rise, stance, spring01((u - 0.80) / 0.20, 1.05));
}

KeyPose blendKeyPose(const KeyPose& a, const KeyPose& b, double t) {
  return lerpKey(a, b, clampd(t, 0.0, 1.0));
}

// Ключевая поза -> локальные суставы Pose. Таз ставится от опорной ступни:
// нижняя нога прижата к земле (y = 0), высота таза идёт от сгиба колена,
// корпус и голова едут вместе с тазом, не заваливаясь назад.
Pose keyToPose(const KeyPose& k) {
  Pose p;
  const double th = kThigh, sh = kThigh * 0.95;
  auto leg = [&](double hipA, double kneeA, Vec2& rel) {
    double kx = std::sin(hipA) * th, ky = std::cos(hipA) * th;
    double ka = hipA - kneeA;
    rel.x = kx + std::sin(ka) * sh;
    rel.y = ky + std::cos(ka) * sh + kAnkleH;
  };
  Vec2 relL, relR;
  leg(k.hipL, k.kneeL, relL);
  leg(k.hipR, k.kneeR, relR);
  double support = std::max(relL.y, relR.y);
  p.hip = Vec2{0.5 * (relL.x + relR.x) + k.pelvisOffset.x * 0.25,
               -support + k.pelvisOffset.y * 0.35};
  p.footL = Vec2{relL.x + p.hip.x - 0.5 * (relL.x + relR.x),
                 relL.y + p.hip.y};
  p.footR = Vec2{relR.x + p.hip.x - 0.5 * (relL.x + relR.x),
                 relR.y + p.hip.y};
  p.footL.y = std::min(0.0, p.footL.y);
  p.footR.y = std::min(0.0, p.footR.y);
  double lean = k.torsoLean;
  double sx = std::sin(lean), sy = std::cos(lean);
  p.chest = p.hip + Vec2{kSpine * sx, -kSpine * sy};
  p.neck = p.chest + Vec2{kNeck * sx * 0.8, -kNeck * sy};
  p.head = p.neck + Vec2{kHeadUp * (sx + std::sin(k.headTilt)), -kHeadUp * sy};
  p.handR = Vec2{std::cos(k.shoulderR) * 54.0, std::sin(k.shoulderR) * 54.0};
  p.handL = Vec2{std::cos(k.shoulderL) * 54.0, std::sin(k.shoulderL) * 54.0};
  return p;
}

}  // namespace phys // end
