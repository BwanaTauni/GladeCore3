// grass_field.cpp — пружины наклона лезвий травы: ветер, порыв, примятость
// ступнёй, толчок ударной волны; ломаная из трёх сегментов для отрисовки.
#include "grass_field.hpp"

#include <cmath>

#include "atom_world.hpp"

namespace phys {

namespace {

constexpr double kWindLean = 0.0035;   // наклон на единицу ветра
constexpr double kLeanSpring = 0.085;  // доля жёсткости материала
constexpr double kLeanDamp = 0.85;     // доля демпфера материала
constexpr double kCrushDecay = 1.5;    // скорость распрямления, 1/с
constexpr double kCrushLean = 1.22;    // наклон примятости
constexpr double kMaxLean = 1.45;

}  // namespace

void GrassField::build(Rng& rng, double x0, double x1, double y,
                       double scale) {
  count = 0;
  for (int i = 0; i < kBlades; ++i) {
    double t = (static_cast<double>(i) + 0.5) / static_cast<double>(kBlades);
    double jitter = rng.range(-1.0, 1.0) * ((x1 - x0) / kBlades) * 1.6;
    GrassBlade& b = blades[static_cast<std::size_t>(count++)];
    b = GrassBlade{};
    b.x = x0 + (x1 - x0) * t + jitter;
    b.y = y;
    b.height = rng.range(24.0, 46.0) * scale;
    b.phase = rng.f01() * kTau;
    b.lean = rng.range(-0.08, 0.08);
    b.crushDir = rng.f01() < 0.5 ? -1.0 : 1.0;
  }
}

void GrassField::crushAt(double x, double radius, double dirX,
                         double strength) {
  for (int i = 0; i < count; ++i) {
    GrassBlade& b = blades[static_cast<std::size_t>(i)];
    double d = std::fabs(b.x - x);
    if (d > radius) continue;
    double k = (1.0 - d / radius) * strength;
    if (k > b.crush) {
      b.crush = k;
      b.crushDir = dirX >= 0.0 ? 1.0 : -1.0;
    }
  }
}

void GrassField::blast(Vec2 center, double radius, Vec2 dir, double force) {
  Vec2 d = norm(dir);
  for (int i = 0; i < count; ++i) {
    GrassBlade& b = blades[static_cast<std::size_t>(i)];
    Vec2 root{b.x, b.y};
    double dist = len(root - center);
    if (dist > radius) continue;
    double fall = 1.0 - dist / radius;
    Vec2 away = norm(root - center);
    double push = (d.x * 0.6 + away.x * 0.7) * force * fall * 0.004;
    b.leanVel += push;
    if (b.crush < 0.35 * fall) b.crush = 0.35 * fall;
  }
}

void GrassField::step(double dt, const Wind& wind, double time) {
  double k = mat.stiffness * kLeanSpring;
  double d = mat.damping * kLeanDamp;
  double windLean = wind.vec.x * mat.windSensitivity * kWindLean;
  for (int i = 0; i < count; ++i) {
    GrassBlade& b = blades[static_cast<std::size_t>(i)];
    double sway = std::sin(time * 2.7 + b.phase) * 0.07;
    double target = windLean + sway;
    if (b.crush > 0.0) {
      target = lerpd(target, b.crushDir * kCrushLean, b.crush);
      b.crush -= dt * kCrushDecay;
      if (b.crush < 0.0) b.crush = 0.0;
    }
    target = clampd(target, -kMaxLean, kMaxLean);
    double acc = (target - b.lean) * k - b.leanVel * d;
    b.leanVel += acc * dt;
    b.lean += b.leanVel * dt;
    b.lean = clampd(b.lean, -kMaxLean - 0.1, kMaxLean + 0.1);
  }
}

Vec2 GrassField::pointOf(int i, int seg) const {
  const GrassBlade& b = blades[static_cast<std::size_t>(i)];
  double shrink = 1.0 - 0.42 * b.crush;
  double full = b.height * shrink;
  double segLen = full / static_cast<double>(kSegs);
  Vec2 p{b.x, b.y};
  for (int s = 0; s < seg; ++s) {
    double frac = static_cast<double>(s + 1) / static_cast<double>(kSegs);
    double ang = b.lean * frac;
    p = p + Vec2{std::sin(ang) * segLen, -std::cos(ang) * segLen};
  }
  return p;
}

Vec2 GrassField::tipOf(int i) const { return pointOf(i, kSegs); }

}  // namespace phys // end
