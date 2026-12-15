// wind.cpp — расчёт вектора ветра в точке: база 12 px/с плюс синусоидальные порывы.
#include "wind.hpp"

#include <cmath>

namespace phys {

using core::Vec2;

namespace {
constexpr float kBase = 12.f;
constexpr float kGust = 26.f;
}  // namespace

void Wind::update(float dt) {
  if (dt <= 0.f) return;
  time += dt;
  float slow = 0.5f + 0.5f * std::sin(time * 0.21f);
  dirDeg = 25.f + 22.f * std::sin(time * 0.13f) + 8.f * std::sin(time * 0.31f);
  strength = 0.3f + 0.45f * slow * (0.7f + 0.3f * std::sin(time * 0.9f));
  if (strength < 0.05f) strength = 0.05f;
}

float Wind::strengthAt(float t) const {
  float s = 0.35f + 0.35f * std::sin(t * 0.6f) + 0.2f * std::sin(t * 1.7f + 1.3f);
  if (s < 0.05f) s = 0.05f;
  if (s > 1.0f) s = 1.0f;
  return s;
}

Vec2 Wind::at(Vec2 pos, float t) const {
  float a = dirDeg * 0.017453292f;
  Vec2 dir{std::cos(a), std::sin(a)};
  float wave = std::sin((pos.x * dir.x + pos.y * dir.y) * 0.035f - t * 2.4f);
  float gust = 0.5f + 0.5f * wave;
  float amp = kBase + kGust * strengthAt(t) * (0.35f + 0.65f * gust);
  return dir * amp;
}

}  // namespace phys end
