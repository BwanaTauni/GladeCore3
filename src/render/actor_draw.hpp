#pragma once
// actor_draw.hpp — отрисовка фигуры игрока по скелету: свет, шарф, кисти, топор.
#include "world_draw.hpp"

namespace rnd {

// Рисует игрока по точкам скелета (phys::ActorRig из c.fx) с учётом света.
void drawActorSkeleton(const DrawCtx& c);

}  // namespace rnd // end
