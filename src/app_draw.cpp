// app_draw.cpp — кадр приложения: мир, HUD, окна, перетаскивание, подсказки.
#include <cmath>

#include "app.hpp"
#include "render/camera.hpp"
#include "render/palette.hpp"
#include "render/gfx.hpp"
#include "render/sky.hpp"
#include "render/ui_frame.hpp"
#include "render/world_draw.hpp"

namespace app {

using core::Vec2;

void render(App& a) {
  gfx::clear(pal::kGrass0);
  rnd::DrawCtx c;
  c.ses = &a.ses;
  c.fx = &a.fx;
  c.cam = &a.cam;
  c.font = &a.font;
  c.time = a.playTime;
  c.hoverTreeId = (a.ui.invOpen || a.buildMode) ? -1 : a.hoverId;
  c.ghostOn = a.buildMode;
  c.ghostOk = a.ghostOk;
  if (a.buildMode) {
    const core::ObjDef* def = a.ses.reg.object("workbench");
    float side = (def && def->footprint > 0)
                     ? static_cast<float>(def->footprint)
                     : 16.f;
    c.ghost = Vec2{a.ghostCorner.x + side * 0.5f, a.ghostCorner.y + side * 0.5f};
  }
  rnd::drawWorld(c);
  a.ui.hint.clear();
  if (!a.ui.invOpen && !a.buildMode) {
    int wb = a.ses.workbenchInAura(a.ses.player.pos);
    if (wb >= 0) a.ui.hint = "E — ВЕРСТАК";
    else if (a.hoverId >= 0) a.ui.hint = "ЛКМ ИЛИ ПРОБЕЛ — РУБИТЬ";
    else if (a.ses.inv.count("wood_log") >= 6 && !a.hintDone)
      a.ui.hint = "B — ПОСТРОИТЬ ВЕРСТАК";
  } else if (a.buildMode) {
    a.ui.hint = a.ghostOk ? "E — ПОСТРОИТЬ, ПКМ — ОТМЕНА"
                          : "МЕСТО ЗАНЯТО ИЛИ НЕ ХВАТАЕТ БРЁВЕН";
  }
  rnd::drawUi(a.ui, a.ses);
}

}  // namespace app end
