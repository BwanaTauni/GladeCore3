#pragma once
// actor_shade.hpp — свет на персонаже: ключевой свет солнца, тёплый свет лампы.
#include "../core/math2d.hpp"
#include "world_draw.hpp"

namespace rnd {

struct ActorLight {
  core::Vec2 keyDir{0.35f, -0.94f};
  float keyStrength = 0.85f;
  float warmGlow = 0.f;
  core::Vec2 warmDir{0.f, 1.f};
};

// Свет для фигуры игрока: солнце/луна по часу суток + ближайший верстак.
ActorLight computeActorLight(const DrawCtx& c);

// Прямоугольник с фаской: base, полоса света к ключевому свету (1-2 px),
// полоса тени напротив, тёплый обод к лампе при warmGlow > 0.12;
// outline = true добавляет контур 1 px чернилами вокруг детали.
void shadedRect(int x, int y, int w, int h, gfx::Col base, gfx::Col hi,
                gfx::Col sh, const ActorLight& lt, bool outline = false);

}  // namespace rnd // end
