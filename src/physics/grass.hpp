#pragma once
// grass.hpp — поле травы: 4200 стеблей, пружина изгиба, ветер и приминание.
#include <cstdint>
#include <vector>

#include "../core/math2d.hpp"
#include "../core/rng.hpp"
#include "wind.hpp"

namespace phys {

struct GrassStem {
  float x = 0.f;
  float y = 0.f;
  float h = 4.f;
  float lean = 0.f;
  uint8_t shade = 0;
  core::Vec2 bend;
  core::Vec2 vel;
  float crush = 0.f;
};

struct CrushSource {
  core::Vec2 pos;
  float radius = 0.f;
  float force = 1.f;
};

struct GrassField {
  std::vector<GrassStem> stems;
  float boundsW = 1400.f;
  float boundsH = 900.f;
  uint32_t seed = 1u;

  void init(uint32_t sd, float w, float h, int count);
  void update(float dt, const Wind& wind, float windTime, core::Vec2 playerPos,
              const std::vector<CrushSource>& extra);
  core::Vec2 tip(const GrassStem& s) const;
  float visualHeight(const GrassStem& s) const;
};

}  // namespace phys // end
