#pragma once
// math2d.hpp — математика песочницы: вектор, ГПСЧ Xorshift64, шум и завихрения.
// Всё в double и повторено в JS бит-в-бит: генератор, хеш и шум детерминированы.
#include <cmath>
#include <cstdint>

namespace phys {

inline constexpr double kTau = 6.283185307179586;

struct Vec2 {
  double x = 0.0;
  double y = 0.0;
};

inline Vec2 v2(double x, double y) { return Vec2{x, y}; }
inline Vec2 operator+(Vec2 a, Vec2 b) { return Vec2{a.x + b.x, a.y + b.y}; }
inline Vec2 operator-(Vec2 a, Vec2 b) { return Vec2{a.x - b.x, a.y - b.y}; }
inline Vec2 operator*(Vec2 a, double s) { return Vec2{a.x * s, a.y * s}; }
inline Vec2 operator*(double s, Vec2 a) { return Vec2{a.x * s, a.y * s}; }
inline double dot(Vec2 a, Vec2 b) { return a.x * b.x + a.y * b.y; }
inline double len(Vec2 a) { return std::sqrt(a.x * a.x + a.y * a.y); }
inline Vec2 norm(Vec2 a) {
  double l = len(a);
  return l > 1e-9 ? Vec2{a.x / l, a.y / l} : Vec2{0.0, 0.0};
}
inline Vec2 lerp(Vec2 a, Vec2 b, double t) {
  return Vec2{a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
}
inline double clampd(double v, double lo, double hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}
inline double lerpd(double a, double b, double t) { return a + (b - a) * t; }
inline Vec2 rotate(Vec2 v, double ang) {
  double c = std::cos(ang);
  double s = std::sin(ang);
  return Vec2{v.x * c - v.y * s, v.x * s + v.y * c};
}
inline Vec2 clampBox(Vec2 p, double x0, double y0, double x1, double y1) {
  return Vec2{clampd(p.x, x0, x1), clampd(p.y, y0, y1)};
}
inline Vec2 fromAngle(double a) { return Vec2{std::cos(a), std::sin(a)}; }

// ГПСЧ Xorshift64: 64-битное состояние, в JS повторён через BigInt.
struct Rng {
  std::uint64_t state = 0x9E3779B97F4A7C15ull;
  explicit Rng(std::uint64_t seed) : state(seed ? seed : 1ull) {}
  std::uint64_t next() {
    std::uint64_t x = state;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    state = x;
    return x;
  }
  double f01() {
    return static_cast<double>(next() >> 11) * (1.0 / 9007199254740992.0);
  }
  double range(double a, double b) { return a + (b - a) * f01(); }
};

inline std::uint32_t hashU(std::uint32_t x) {
  x ^= x >> 16;
  x *= 0x7feb352du;
  x ^= x >> 15;
  x *= 0x846ca68bu;
  x ^= x >> 16;
  return x;
}

inline double hash01(std::uint32_t x) {
  return static_cast<double>(hashU(x) & 0xFFFFFFu) / 16777216.0;
}

inline double hash01xy(int xi, int yi, std::uint32_t seed) {
  std::uint32_t h = static_cast<std::uint32_t>(xi) * 374761393u ^
                    static_cast<std::uint32_t>(yi) * 668265263u ^ seed;
  return hash01(h);
}

// Гладкий value-noise 0..1 по целочисленной решётке.
inline double vnoise(double x, double y, std::uint32_t seed) {
  int xi = static_cast<int>(std::floor(x));
  int yi = static_cast<int>(std::floor(y));
  double fx = x - static_cast<double>(xi);
  double fy = y - static_cast<double>(yi);
  double ux = fx * fx * (3.0 - 2.0 * fx);
  double uy = fy * fy * (3.0 - 2.0 * fy);
  double a = hash01xy(xi, yi, seed);
  double b = hash01xy(xi + 1, yi, seed);
  double c = hash01xy(xi, yi + 1, seed);
  double d = hash01xy(xi + 1, yi + 1, seed);
  return lerpd(lerpd(a, b, ux), lerpd(c, d, ux), uy);
}

// Фрактальный шум: три октавы, диапазон примерно от -1 до 1.
inline double fbm2(double x, double y, std::uint32_t seed) {
  double v = vnoise(x, y, seed) * 0.62;
  v += vnoise(x * 2.03, y * 2.03, seed + 17u) * 0.26;
  v += vnoise(x * 4.11, y * 4.11, seed + 53u) * 0.12;
  return v * 2.0 - 1.0;
}

// Вихревое поле (curl) из двух шумовых потенциалов: живые завихрения.
inline Vec2 curl2(double x, double y, std::uint32_t seed) {
  const double e = 0.35;
  double n1 = fbm2(x, y + e, seed);
  double n2 = fbm2(x, y - e, seed);
  double n3 = fbm2(x + e, y, seed + 101u);
  double n4 = fbm2(x - e, y, seed + 101u);
  return Vec2{(n1 - n2) / (2.0 * e), -(n3 - n4) / (2.0 * e)};
}

}  // namespace phys // end
