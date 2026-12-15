#pragma once
// world_draw.hpp — отрисовка поляны: земля, трава, объекты, игрок, частицы, свет.
#include "../core/session.hpp"
#include "../physics/fx_bindings.hpp"
#include "camera.hpp"
#include "font.hpp"
#include "gfx.hpp"

namespace rnd {

struct DrawCtx {
  const core::GameSession* ses = nullptr;
  const phys::FxSystems* fx = nullptr;
  Camera3Q* cam = nullptr;
  const BitmapFont* font = nullptr;
  float time = 0.f;
  int hoverTreeId = -1;
  bool ghostOn = false;
  bool ghostOk = false;
  core::Vec2 ghost{0.f, 0.f};
};

void drawWorld(const DrawCtx& c);
void drawGround(const DrawCtx& c);
void drawGrass(const DrawCtx& c);
void drawTree(const DrawCtx& c, const core::Entity& e);
void drawStump(const DrawCtx& c, const core::Entity& e);
void drawWorkbench(const DrawCtx& c, const core::Entity& e);
void drawDrop(const DrawCtx& c, const core::Entity& e);
void drawPlayer(const DrawCtx& c);
void drawParticles(const DrawCtx& c);
void drawLights(const DrawCtx& c);
void drawGhost(const DrawCtx& c);

}  // namespace rnd // end
