#pragma once
// fx_bindings.hpp — связка событий симуляции с частицами, качанием и тряской.
#include <cstdint>
#include <vector>

#include "../core/events.hpp"
#include "../core/world.hpp"
#include "../core/player.hpp"
#include "actor_rig.hpp"
#include "grass.hpp"
#include "particles.hpp"
#include "sway.hpp"
#include "wind.hpp"

namespace phys {

struct FxSystems {
  Wind wind;
  GrassField grass;
  ParticleSystem particles;
  Sway sway;
  std::vector<CrushSource> crush;
  ActorRig actor;
  float shake = 0.f;
  float shakeT = 0.f;
  float time = 0.f;
  std::uint64_t fxSeed = 1ull;
};

void onEvents(const core::EventQueue& q, const core::World& world,
              FxSystems& fx);
void spawnAmbient(FxSystems& fx, float hour, float dt, core::Vec2 around);
void stepActorFx(FxSystems& fx, const core::Player& pl, core::Vec2 aimWorld,
                 float dt);

}  // namespace phys // end
