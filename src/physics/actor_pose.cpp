// actor_pose.cpp — ключевые позы героя: стойка 3/4, широкий бег, трёхфазный удар.
#include "actor_pose.hpp"

#include <cmath>

namespace phys {

using core::Vec2;

namespace {

constexpr float kPi = 3.1415927f;
constexpr float kStanceDrop = 1.8f;   // присед боевой стойки
constexpr float kChopBack = -2.25f;   // замах над плечом
constexpr float kChopHit = 1.15f;     // удар вниз-вперёд
constexpr float kRunAmp = 1.f;

float smooth01(float t) {
  t = core::clampf(t, 0.f, 1.f);
  return t * t * (3.f - 2.f * t);
}

// Кисть по углу от плеча: вперёд = +x, вниз = +y; длина руки <= 17.
Vec2 armPoint(Vec2 sh, float ang, float reach) {
  return sh + Vec2{std::cos(ang) * reach, std::sin(ang) * reach};
}

}  // namespace

void poseIdle(float t, Pose& p) {
  float sway = std::sin(t * 1.55f);
  float breath = std::sin(t * 2.3f);
  float guard = std::sin(t * 1.55f + 0.7f);
  p.hip = Vec2{sway * 1.5f, -(kHipH - kStanceDrop) - 0.3f * std::fabs(sway)};
  p.chest = p.hip + Vec2{2.2f + sway * 0.8f, -kChestUp + 0.8f * breath};
  p.head = p.chest + Vec2{1.6f, -kHeadUp - 0.5f * breath};
  p.footR = Vec2{4.2f + sway * 0.3f, 0.f};
  p.footL = Vec2{-3.6f - sway * 0.2f, 0.f};
  Vec2 shR{kShoulderHalf + 0.6f, kShoulderDown};
  Vec2 shL{-kShoulderHalf - 0.6f, kShoulderDown};
  p.handR = armPoint(shR, 0.29f + 0.05f * guard, 12.6f);
  p.handL = armPoint(shL, 1.24f + 0.07f * std::sin(t * 1.55f + 2.1f), 12.8f);
  p.swing = 0.25f + 0.06f * guard;
}

void poseRun(float g, float amp, Pose& p) {
  amp *= kRunAmp;
  float stride = 9.5f * amp;
  float lift = 4.6f * amp;
  float bob = std::fabs(std::sin(g)) * 1.8f * amp;
  p.hip = Vec2{0.f, -(kHipH - 1.4f) - bob};
  float sL = std::sin(g + kPi), sR = std::sin(g);
  p.footL = Vec2{sL * stride, -std::max(0.f, std::cos(g + kPi)) * lift};
  p.footR = Vec2{sR * stride, -std::max(0.f, std::cos(g)) * lift};
  p.chest = p.hip + Vec2{2.6f + 2.2f * amp, -kChestUp + 0.6f};
  p.head = p.chest + Vec2{1.4f + 1.2f * amp, -kHeadUp};
  Vec2 shR{kShoulderHalf + 0.6f, kShoulderDown};
  Vec2 shL{-kShoulderHalf - 0.6f, kShoulderDown};
  float sw = 0.82f * amp;
  p.handR = armPoint(shR, 1.32f + sw * sR, 14.0f);
  p.handL = armPoint(shL, 1.32f - sw * sR, 14.0f);
  p.swing = -0.55f;
}

void poseChop(float u, Pose& p) {
  float angle = kSwingIdle, torso = 0.f, crouch = 0.f, reach = 11.2f;
  if (u <= 0.28f) {
    float k = smooth01(u / 0.28f);
    angle = core::lerpf(kSwingIdle, kChopBack, k);
    torso = -2.4f * k;
    crouch = 1.0f * k;
    reach = core::lerpf(11.2f, 9.2f, k);
  } else if (u <= 0.58f) {
    float k = smooth01((u - 0.28f) / 0.30f);
    angle = core::lerpf(kChopBack, kChopHit, k);
    torso = core::lerpf(-2.4f, 5.2f, k);
    crouch = core::lerpf(1.0f, -2.0f, k);
    reach = core::lerpf(9.2f, 16.0f, k);
  } else {
    float k = smooth01((u - 0.58f) / 0.42f);
    angle = kChopHit + 0.22f * std::sin(k * kPi);
    torso = core::lerpf(5.2f, 0.f, k);
    crouch = core::lerpf(-2.0f, 0.f, k);
    reach = core::lerpf(16.0f, 11.2f, k);
  }
  p.hip = Vec2{-0.35f * torso, -(kHipH - 1.4f) + 0.7f * crouch};
  p.chest = p.hip + Vec2{2.2f + torso, -kChestUp};
  p.head = p.chest + Vec2{1.6f + 0.3f * torso, -kHeadUp};
  float step = torso > 0.f ? 1.8f * (torso / 5.2f) : 0.f;
  p.footR = Vec2{4.2f + step, 0.f};
  p.footL = Vec2{-3.6f - step * 0.5f, 0.f};
  Vec2 dir = core::fromAngle(angle);
  Vec2 shR{kShoulderHalf * 0.85f + 1.0f, kShoulderDown};
  p.swing = angle;
  p.handR = shR + dir * reach;
  p.handL = p.handR - dir * 3.0f + Vec2{1.6f, 2.2f};
}

namespace {

Vec2 lerpV(Vec2 a, Vec2 b, float t) { return a + (b - a) * t; }

}  // namespace

Pose blendPose(const Pose& a, const Pose& b, float t) {
  Pose o;
  o.hip = lerpV(a.hip, b.hip, t);
  o.chest = lerpV(a.chest, b.chest, t);
  o.head = lerpV(a.head, b.head, t);
  o.footL = lerpV(a.footL, b.footL, t);
  o.footR = lerpV(a.footR, b.footR, t);
  o.handL = lerpV(a.handL, b.handL, t);
  o.handR = lerpV(a.handR, b.handR, t);
  o.swing = core::lerpf(a.swing, b.swing, t);
  return o;
}

}  // namespace phys end
