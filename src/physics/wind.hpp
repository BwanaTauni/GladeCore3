#pragma once
// wind.hpp — поле ветра: база + порывы, бегущая волна по направлению ветра.
#include "../core/math2d.hpp"

namespace phys {

struct Wind {
  float time = 0.f;
  float dirDeg = 25.f;
  float strength = 0.35f;

  void update(float dt);
  core::Vec2 at(core::Vec2 pos, float t) const;
  float strengthAt(float t) const;
};

}  // namespace phys // end
