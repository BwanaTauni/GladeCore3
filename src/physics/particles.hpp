#pragma once
// particles.hpp — пул частиц (2048): листья, щепа, пыль, искры, светлячки.
#include <cstdint>
#include <vector>

#include "../core/math2d.hpp"
#include "wind.hpp"

namespace phys {

enum class PType { LEAF = 0, CHIP, DUST, SPARK, FIREFLY };

struct Particle {
  PType type = PType::DUST;
  core::Vec2 pos;
  core::Vec2 vel;
  float life = 0.f;
  float maxLife = 1.f;
  float size = 1.f;
  float spin = 0.f;
  uint8_t tone = 0;
  bool landed = false;
  float fade = 0.f;
  float groundY = 0.f;
};

struct ParticleSystem {
  static const int kMax = 2048;
  std::vector<Particle> items;
  float time = 0.f;

  ParticleSystem() { items.reserve(kMax); }
  void clear() { items.clear(); }
  Particle& emit(PType t, core::Vec2 pos, core::Vec2 vel, float life,
                 float size, uint8_t tone, float groundY = -1.f);
  void update(float dt, const Wind& wind);
  int count() const { return static_cast<int>(items.size()); }
  int countOf(PType t) const;
};

}  // namespace phys // end
