// app_scenario.cpp — сценарии снимков FHD 1920x1080: шесть кадров для отчёта.
#include <cmath>
#include <cstdio>

#include "app.hpp"
#include "core/save.hpp"
#include "render/gfx.hpp"
#include "render/sky.hpp"

namespace app {

using core::Command;
using core::Vec2;

namespace {

int findTree(const App& a, float nearX, float nearY) {
  int best = -1;
  float bestD = 0.f;
  for (const auto& e : a.ses.world.entities) {
    if (e.type != core::ObjType::TREE) continue;
    float d = core::dist(e.pos, Vec2{nearX, nearY});
    if (best < 0 || d < bestD) {
      best = e.id;
      bestD = d;
    }
  }
  return best;
}

int findTreeInReach(App& a) {
  return a.ses.world.findChopTarget(a.ses.player.pos, a.ses.player.facing,
                                    a.ses.tun.reachCenter);
}

void simTicks(App& a, int n, const Command& cmd) {
  for (int i = 0; i < n; ++i) update(a, cmd, 1.f / 60.f);
}

// Средняя яркость буфера кадра (каждый 4-й пиксель по обеим осям).
float meanLuma() {
  double sum = 0.0;
  int n = 0;
  const gfx::Target& t = gfx::target();
  for (int y = 0; y < t.h; y += 4) {
    for (int x = 0; x < t.w; x += 4) {
      gfx::Col c = gfx::readTarget(x, y);
      sum += 0.2126 * c.r + 0.7152 * c.g + 0.0722 * c.b;
      ++n;
    }
  }
  return n > 0 ? static_cast<float>(sum / static_cast<double>(n)) : 0.f;
}

int finishShot(App& a, const std::string& name, const std::string& file) {
  render(a);
  render(a);
  std::string path = a.outDir + "/" + file;
  bool ok = gfx::exportPng(path);
  if (!ok) {
    std::fprintf(stderr, "SCENARIO_FAIL %s: не удалось записать %s\n",
                 name.c_str(), path.c_str());
    return 1;
  }
  std::printf("SCENARIO_OK %s file=%s mean_luma=%.1f\n", name.c_str(),
              path.c_str(), meanLuma());
  return 0;
}

void resetToShowcase(App& a) {
  core::Status st = core::loadSession(a.ses, "data/fixtures/showcase.json");
  if (!st.ok) {
    std::fprintf(stderr, "фикстура не загружена: %s\n", st.msg.c_str());
  }
  a.cam.snapTo(a.ses.player.pos, a.ses.world.boundsW, a.ses.world.boundsH);
  a.ui.invOpen = false;
  a.ui.craftOpen = false;
  a.buildMode = false;
  a.hoverId = -1;
}

}  // namespace

int scenarioGlade(App& a) {
  Command cmd;
  a.ses.clock = 22.f;
  simTicks(a, 150, cmd);
  return finishShot(a, "shot_glade", "preview_01_glade.png");
}

int scenarioChop(App& a) {
  int tid = findTree(a, 760.f, 560.f);
  const core::Entity* te = a.ses.world.byId(tid);
  if (!te) return 1;
  Vec2 tp = te->pos;
  a.ses.player.pos = Vec2{tp.x, tp.y + 26.f};
  a.ses.player.facing = Vec2{0.f, -1.f};
  a.ses.player.vel = Vec2{0.f, 0.f};
  a.cam.snapTo(a.ses.player.pos, a.ses.world.boundsW, a.ses.world.boundsH);
  if (findTreeInReach(a) < 0) return 1;
  Command cmd;
  simTicks(a, 30, cmd);
  cmd.chopHeld = true;
  cmd.chopPressed = true;
  for (int i = 0; i < 46; ++i) {
    update(a, cmd, 1.f / 60.f);
    if (a.ses.player.swinging && a.ses.player.swingT > 112.f) break;
  }
  return finishShot(a, "shot_chop", "preview_02_chop.png");
}

int scenarioFall(App& a) {
  int tid = findTree(a, 760.f, 560.f);
  core::Entity* te = a.ses.world.byId(tid);
  if (!te) return 1;
  te->hp = 2.f;
  Vec2 tp = te->pos;
  a.ses.player.pos = Vec2{tp.x, tp.y + 26.f};
  a.ses.player.facing = Vec2{0.f, -1.f};
  a.ses.player.vel = Vec2{0.f, 0.f};
  a.cam.snapTo(a.ses.player.pos, a.ses.world.boundsW, a.ses.world.boundsH);
  Command cmd;
  cmd.chopHeld = true;
  cmd.chopPressed = true;
  int guard = 0;
  while (guard++ < 40) {
    update(a, cmd, 1.f / 60.f);
    const core::Entity* t2 = a.ses.world.byId(tid);
    if (t2 && t2->state == core::EntState::FALLING) break;
  }
  cmd.chopHeld = false;
  cmd.chopPressed = false;
  int landed = 0;
  while (landed++ < 70) {
    update(a, cmd, 1.f / 60.f);
    const core::Entity* t2 = a.ses.world.byId(tid);
    if (!t2 || t2->state != core::EntState::FALLING) break;
  }
  simTicks(a, 28, cmd);
  return finishShot(a, "shot_fall", "preview_03_fall_logs.png");
}

int scenarioInventory(App& a) {
  resetToShowcase(a);
  Command cmd;
  simTicks(a, 30, cmd);
  a.ui.invOpen = true;
  a.ui.craftOpen = false;
  gfx::setSoftMouse(206.f, 140.f);
  updateUiState(a);
  return finishShot(a, "shot_inventory", "preview_04_inventory_doll.png");
}

int scenarioWorkbench(App& a) {
  resetToShowcase(a);
  for (const auto& e : a.ses.world.entities) {
    if (e.type == core::ObjType::WORKBENCH) {
      a.ses.player.pos = Vec2{e.pos.x + 4.f, e.pos.y + 22.f};
      break;
    }
  }
  a.ses.player.facing = Vec2{0.f, -1.f};
  a.cam.snapTo(a.ses.player.pos, a.ses.world.boundsW, a.ses.world.boundsH);
  Command cmd;
  simTicks(a, 40, cmd);
  a.ui.invOpen = true;
  a.ui.craftOpen = true;
  gfx::setSoftMouse(320.f, 145.f);
  updateUiState(a);
  return finishShot(a, "shot_workbench", "preview_05_workbench_craft.png");
}

int scenarioNight(App& a) {
  resetToShowcase(a);
  a.ses.clock = 158.f;
  a.ses.day = 1;
  for (const auto& e : a.ses.world.entities) {
    if (e.type == core::ObjType::WORKBENCH) {
      a.ses.player.pos = Vec2{e.pos.x + 10.f, e.pos.y + 26.f};
      break;
    }
  }
  a.ses.player.facing = Vec2{0.f, -1.f};
  a.ses.player.hitFlash = 0.f;
  a.cam.snapTo(a.ses.player.pos, a.ses.world.boundsW, a.ses.world.boundsH);
  Command cmd;
  simTicks(a, 90, cmd);
  return finishShot(a, "shot_night", "preview_06_night.png");
}

int runScenario(App& a, const std::string& name) {
  a.ui.invOpen = false;
  a.ui.craftOpen = false;
  a.ui.debug = false;
  if (name == "shot_glade") return scenarioGlade(a);
  if (name == "shot_chop") return scenarioChop(a);
  if (name == "shot_fall") return scenarioFall(a);
  if (name == "shot_inventory") return scenarioInventory(a);
  if (name == "shot_workbench") return scenarioWorkbench(a);
  if (name == "shot_night") return scenarioNight(a);
  std::fprintf(stderr, "неизвестный сценарий: %s\n", name.c_str());
  return 2;
}

}  // namespace app end
