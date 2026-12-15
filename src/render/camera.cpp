// camera.cpp — плавное следование за игроком и визуальная тряска камеры.
#include "camera.hpp"

#include <cmath>

namespace rnd {

using core::Vec2;

void Camera3Q::clampToWorld(float worldW, float worldH) {
  auto clampAxis = [](float v, float half, float total) -> float {
    if (total <= half * 2.f) return total * 0.5f;
    if (v < half) return half;
    if (v > total - half) return total - half;
    return v;
  };
  pos.x = clampAxis(pos.x, halfW, worldW);
  pos.y = clampAxis(pos.y, halfH, worldH);
}

void Camera3Q::snapTo(Vec2 target, float worldW, float worldH) {
  pos = target;
  clampToWorld(worldW, worldH);
  shake = Vec2{0.f, 0.f};
  shakeT = 0.f;
  shakeAmp = 0.f;
}

void Camera3Q::update(float dt, Vec2 target, float followS, float offsetUp,
                      float worldW, float worldH) {
  Vec2 goal{target.x, target.y - offsetUp};
  pos = core::damp(pos, goal, followS > 0.f ? followS : 10.f, dt);
  clampToWorld(worldW, worldH);
  if (shakeT > 0.f) {
    shakeT -= dt;
    float k = shakeT > 0.f ? shakeT / 0.2f : 0.f;
    shake = Vec2{std::sin(shakeT * 91.f) * shakeAmp * k,
                 std::cos(shakeT * 67.f) * shakeAmp * k};
    if (shakeT <= 0.f) {
      shake = Vec2{0.f, 0.f};
      shakeAmp = 0.f;
    }
  }
}

void Camera3Q::addShake(float amp, float dur) {
  shakeAmp = amp;
  shakeT = dur;
}

Vec2 Camera3Q::toScreen(Vec2 w) const {
  return Vec2{w.x - pos.x + halfW + shake.x, w.y - pos.y + halfH + shake.y};
}

Vec2 Camera3Q::toWorld(Vec2 s) const {
  return Vec2{s.x - halfW + pos.x - shake.x, s.y - halfH + pos.y - shake.y};
}

}  // namespace rnd end
