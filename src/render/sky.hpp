#pragma once
// sky.hpp — сутки и свет: ключевые кадры таблицы 3.6 и интерполяция между ними.
#include "../core/math2d.hpp"
#include "gfx.hpp"

namespace rnd {

struct LightState {
  gfx::Col ambient{235, 232, 215, 255};
  gfx::Col sun{255, 235, 184, 255};
  float shadow = 0.32f;
  float night = 0.f;        // 0 — день, 1 — глубокая ночь
  float evening = 0.f;      // 0 — нет, 1 — тёплый вечер
  core::Vec2 sunDir{0.35f, -0.94f};
};

LightState lightAtHour(float hour);
core::Vec2 sunDirAtHour(float hour);

}  // namespace rnd // end
