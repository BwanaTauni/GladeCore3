// sky.cpp — расчёт света и направления солнца по часу суток (таблица 3.6).
#include "sky.hpp"

#include "palette.hpp"

#include <cmath>

namespace rnd {

using gfx::Col;
using namespace pal;

namespace {

struct Key {
  float hour;
  Col ambient;
  Col sun;
  float shadow;
};

const Key kKeys[] = {
    {6.0f, kLightDawnAmb, kLightDawnSun, 0.30f},
    {8.0f, kLightDayAmb, kLightDaySun, 0.32f},
    {16.0f, kLightDayAmb, kLightDaySun, 0.32f},
    {18.5f, kLightDuskAmb, kLightDuskSun, 0.40f},
    {20.0f, kLightNightAmb, kLightNightSun, 0.18f},
    {29.0f, kLightNightAmb, kLightNightSun, 0.18f},
};

Col lerpCol(Col a, Col b, float t) { return gfx::mix(a, b, t); }

}  // namespace

LightState lightAtHour(float hour) {
  float h = hour;
  if (h < 6.f) h += 24.f;
  const int n = static_cast<int>(sizeof(kKeys) / sizeof(kKeys[0]));
  int i = 0;
  for (; i + 1 < n; ++i)
    if (h >= kKeys[i].hour && h <= kKeys[i + 1].hour) break;
  if (i + 1 >= n) i = n - 2;
  float span = kKeys[i + 1].hour - kKeys[i].hour;
  float t = span > 1e-4f ? (h - kKeys[i].hour) / span : 0.f;
  if (t < 0.f) t = 0.f;
  if (t > 1.f) t = 1.f;
  LightState s;
  s.ambient = lerpCol(kKeys[i].ambient, kKeys[i + 1].ambient, t);
  s.sun = lerpCol(kKeys[i].sun, kKeys[i + 1].sun, t);
  s.shadow = kKeys[i].shadow + (kKeys[i + 1].shadow - kKeys[i].shadow) * t;
  s.night = (hour >= 20.f || hour < 5.f) ? 1.f
            : (hour >= 19.f ? (hour - 19.f) : (hour < 6.f ? (6.f - hour) / 1.f : 0.f));
  if (hour >= 20.f || hour < 5.f) s.night = 1.f;
  s.evening = (hour >= 17.f && hour < 20.f)
                  ? std::sin((hour - 17.f) / 3.f * 3.14159f)
                  : 0.f;
  s.sunDir = sunDirAtHour(hour);
  return s;
}

core::Vec2 sunDirAtHour(float hour) {
  // Солнце идёт по дуге с востока (6:00) на запад (20:00); ночью — луна.
  float t = (hour - 6.f) / 14.f;
  float ang = 3.14159f * t;
  core::Vec2 dir{std::cos(ang), -std::sin(ang)};
  if (hour >= 20.f || hour < 5.f) dir = core::Vec2{0.35f, -0.94f};
  return core::norm(dir);
}

}  // namespace rnd end
