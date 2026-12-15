// app_update.cpp — шаг приложения: симуляция, физика, события, камера, интерфейс.
#include <cmath>
#include <vector>

#include "app.hpp"
#include "render/gfx.hpp"

namespace app {

using core::Ev;
using core::Vec2;

namespace {

void decayCrush(phys::FxSystems& fx, float dt) {
  for (std::size_t i = 0; i < fx.crush.size();) {
    fx.crush[i].force -= dt * 1.15f;
    if (fx.crush[i].force <= 0.f)
      fx.crush.erase(fx.crush.begin() + static_cast<long>(i));
    else
      ++i;
  }
}

void stepPhysics(App& a, float dt) {
  phys::FxSystems& fx = a.fx;
  fx.time += dt;
  fx.wind.update(dt);
  decayCrush(fx, dt);
  std::vector<phys::CrushSource> extra = fx.crush;
  fx.grass.update(dt, fx.wind, fx.time, a.ses.player.pos, extra);
  fx.sway.update(dt, 0.055f * std::sin(fx.time * 0.9f));
  fx.particles.update(dt, fx.wind);
  fx.wind.update(0.f);
}

void handleEventFx(App& a) {
  const core::EventQueue& q = a.ses.events;
  int chop = 0, fall = 0, pickup = 0, place = 0, craft = 0, deny = 0, equip = 0;
  for (int i = 0; i < q.count; ++i) {
    const core::EvRec& r = q.at(i);
    switch (r.type) {
      case Ev::CHOP_HIT: ++chop; break;
      case Ev::TREE_LAND: ++fall; break;
      case Ev::PICKUP: ++pickup; break;
      case Ev::PLACE_OK: ++place; break;
      case Ev::CRAFT_OK: ++craft; break;
      case Ev::EQUIP: ++equip; break;
      case Ev::DENY: ++deny; break;
      default: break;
    }
  }
  if (a.audioOn && a.audio.ready)
    a.audio.playEvents(chop, fall, pickup, place, craft, deny, equip, 0);
  if (q.count > 0) {
    phys::onEvents(q, a.ses.world, a.fx);
    for (int i = 0; i < q.count; ++i) {
      const core::EvRec& r = q.at(i);
      if (r.type == Ev::TREE_LAND) a.cam.addShake(1.6f, 0.22f);
      if (r.type == Ev::DENY && deny == 1 && r.a <= 0.f)
        pushMsg(a, "НЕ ПОЛУЧАЕТСЯ", 1.2f);
    }
  }
}

}  // namespace

void update(App& a, const core::Command& cmd, float dt) {
  if (dt <= 0.f) return;
  if (dt > 0.1f) dt = 0.1f;
  a.playTime += dt;
  a.ses.tick(cmd);
  handleEventFx(a);
  if (!a.ui.invOpen) {
    if (a.ses.player.moved > 0.01f) {
      a.stepTimer += dt;
      if (a.stepTimer > 0.30f) {
        a.stepTimer = 0.f;
        if (a.audioOn && a.audio.ready) a.audio.playClip(snd::Sfx::STEP);
      }
    } else {
      a.stepTimer = 0.2f;
    }
  }
  stepPhysics(a, dt);
  float hour = a.ses.hourOfDay();
  phys::spawnAmbient(a.fx, hour, dt, a.ses.player.pos);
  float followS = a.ses.tun.cameraFollowS;
  a.cam.update(dt, a.ses.player.pos, followS, a.ses.tun.cameraOffsetUp,
               a.ses.world.boundsW, a.ses.world.boundsH);
  a.ui.msgT -= dt;
  if (a.ui.msgT <= 0.f) {
    a.ui.msg.clear();
    a.ui.msgT = 0.f;
  }
  a.hintTimer += dt;
  updateHover(a);
  if (a.buildMode) computeGhost(a);
  updateUiState(a);
  if (a.ses.player.swinging) a.ses.player.hitFlash = 0.f;
}

int runGame(App& a) {
  while (!gfx::shouldClose()) {
    gfx::pollInput();
    core::Command cmd;
    handleInput(a, cmd);
    if (!a.running) break;
    update(a, cmd, 1.f / 60.f);
    render(a);
    gfx::present();
  }
  return 0;
}

}  // namespace app end
