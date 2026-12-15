// app_util.cpp — вспомогательные действия приложения: прицел, призрак, события, UI.
#include <cmath>

#include "app.hpp"
#include "render/proc_shapes.hpp"
#include "render/sky.hpp"

namespace app {

using core::EntState;
using core::ObjType;
using core::Vec2;

Vec2 aimWorld(App& a) {
  // Прицел — точка впереди игрока: 30 px по направлению лица/прицела.
  Vec2 f = a.ses.player.facing;
  if (core::len(f) < 0.01f) f = Vec2{0.f, -1.f};
  return a.ses.player.pos + core::norm(f) * 30.f;
}

void updateHover(App& a) {
  a.aim = aimWorld(a);
  float reach = a.ses.tun.reachCenter;
  a.hoverId = a.ses.world.findChopTarget(a.ses.player.pos,
                                         a.ses.player.facing, reach);
  if (a.hoverId < 0) {
    // Если впереди ничего нет — ближайшее дерево/пень в радиусе взгляда.
    int best = -1;
    float bestD = 0.f;
    for (const auto& e : a.ses.world.entities) {
      if (e.type != ObjType::TREE && e.type != ObjType::STUMP) continue;
      if (e.state == EntState::FALLING) continue;
      float d = core::dist(e.pos, a.aim);
      if (d > 26.f) continue;
      if (best < 0 || d < bestD) {
        best = e.id;
        bestD = d;
      }
    }
    a.hoverId = best;
  }
}

void pushMsg(App& a, const std::string& m, float t) {
  a.ui.msg = m;
  a.ui.msgT = t;
  a.lastMsg = m;
}

void syncFxFromEvents(App& a) {
  if (a.ses.events.count == 0) return;
  phys::onEvents(a.ses.events, a.ses.world, a.fx);
}

void updateUiState(App& a) {
  a.ui.time = a.playTime;
  a.ui.invOpen = a.ui.invOpen;
  float mx = 0.f, my = 0.f;
  gfx::mousePos(mx, my);
  a.ui.mouseX = mx;
  a.ui.mouseY = my;
  a.ui.hoverHot = -1;
  for (int i = 0; i < a.ses.tun.hotbar; ++i)
    if (rnd::pointIn(rnd::hotbarSlotRect(i), mx, my)) a.ui.hoverHot = i;
  a.ui.hoverInv = -1;
  a.ui.hoverDoll = -1;
  a.ui.hoverRecipe = -1;
  if (a.ui.invOpen) {
    for (int i = 0; i < a.ses.tun.bagSlots(); ++i)
      if (rnd::pointIn(rnd::bagSlotRect(i), mx, my)) a.ui.hoverInv = i;
    for (int es = 0; es < core::EQ_COUNT; ++es)
      if (rnd::pointIn(rnd::dollSlotRect(es), mx, my)) a.ui.hoverDoll = es;
  }
  if (a.ui.craftOpen) {
    int n = static_cast<int>(a.ses.reg.recipes.size());
    for (int i = 0; i < n; ++i)
      if (rnd::pointIn(rnd::craftRowRect(i), mx, my)) a.ui.hoverRecipe = i;
  }
}

void computeGhost(App& a) {
  const core::ObjDef* def = a.ses.reg.object("workbench");
  float side = (def && def->footprint > 0) ? static_cast<float>(def->footprint)
                                           : 16.f;
  float snap = static_cast<float>(a.ses.tun.snap > 0 ? a.ses.tun.snap : 8);
  float wx = std::floor(a.aim.x / snap) * snap;
  float wy = std::floor(a.aim.y / snap) * snap;
  wx -= std::fmod(wx, side) == 0.f ? 0.f : 0.f;
  a.ghostCorner = Vec2{wx, wy};
  bool ok = a.ses.world.insideBounds(a.ghostCorner, side);
  if (ok && a.ses.world.rectBlocked(a.ghostCorner, side, a.ses.player.pos,
                                    a.ses.player.radius))
    ok = false;
  if (ok && def) {
    for (const auto& c : def->buildCost)
      if (a.ses.inv.count(c.id) < c.count) ok = false;
  }
  a.ghostOk = ok;
}

void doBuildAtCursor(App& a) {
  computeGhost(a);
  const core::ObjDef* def = a.ses.reg.object("workbench");
  float side = (def && def->footprint > 0) ? static_cast<float>(def->footprint)
                                           : 16.f;
  core::Status st = a.ses.placeAt("workbench", a.ghostCorner.x,
                                  a.ghostCorner.y);
  if (st.ok) {
    pushMsg(a, "ВЕРСТАК ПОСТРОЕН", 2.0f);
    a.buildMode = false;
  } else if (st.code == "NO_MATERIALS") {
    pushMsg(a, "НУЖНО 6 БРЁВЕН", 2.0f);
  } else {
    pushMsg(a, "ЗДЕСЬ СТРОИТЬ НЕЛЬЗЯ", 2.0f);
  }
  (void)side;
}

void doUseStation(App& a) {
  int wb = a.ses.workbenchInAura(a.ses.player.pos);
  if (wb < 0) {
    pushMsg(a, "НУЖЕН ВЕРСТАК РЯДОМ", 1.6f);
    return;
  }
  a.ui.craftOpen = !a.ui.craftOpen;
  if (a.ui.craftOpen) {
    a.ui.invOpen = true;
    pushMsg(a, "ВЕРСТАК: ВЫБЕРИТЕ РЕЦЕПТ", 1.6f);
  }
}

}  // namespace app end
