#pragma once
// math2d.hpp — плоская математика ядра: векторы, ограничения, сглаживание.
#include <algorithm>
#include <cmath>

namespace core {

struct Vec2 {
  float x = 0.f;
  float y = 0.f;
};

inline Vec2 v2(float x, float y) { return Vec2{x, y}; }
inline Vec2 operator+(Vec2 a, Vec2 b) { return Vec2{a.x + b.x, a.y + b.y}; }
inline Vec2 operator-(Vec2 a, Vec2 b) { return Vec2{a.x - b.x, a.y - b.y}; }
inline Vec2 operator*(Vec2 a, float s) { return Vec2{a.x * s, a.y * s}; }
inline Vec2 operator*(float s, Vec2 a) { return Vec2{a.x * s, a.y * s}; }
inline float dot(Vec2 a, Vec2 b) { return a.x * b.x + a.y * b.y; }
inline float len2(Vec2 a) { return dot(a, a); }
inline float len(Vec2 a) { return std::sqrt(len2(a)); }
inline float dist(Vec2 a, Vec2 b) { return len(a - b); }
inline Vec2 norm(Vec2 a) {
  float l = len(a);
  return l > 1e-6f ? Vec2{a.x / l, a.y / l} : Vec2{0.f, 0.f};
}
inline float clampf(float v, float lo, float hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline Vec2 clampBox(Vec2 p, float x0, float y0, float x1, float y1) {
  return Vec2{clampf(p.x, x0, x1), clampf(p.y, y0, y1)};
}
inline Vec2 damp(Vec2 cur, Vec2 target, float rate, float dt) {
  float t = 1.f - std::exp(-rate * dt);
  return cur + (target - cur) * t;
}
inline bool finite2(Vec2 a) { return std::isfinite(a.x) && std::isfinite(a.y); }
inline Vec2 fromAngle(float a) { return Vec2{std::cos(a), std::sin(a)}; }

}  // namespace core
