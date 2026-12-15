// world_actors.cpp — отрисовка игрока: фигура по скелету из физики.
#include "actor_draw.hpp"
#include "world_draw.hpp"

namespace rnd {

void drawPlayer(const DrawCtx& c) {
  if (!c.ses || !c.cam) return;
  drawActorSkeleton(c);
}

}  // namespace rnd end
