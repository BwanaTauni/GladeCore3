// app_input.cpp — ввод игрока и интерфейса: клавиши, мышь, перетаскивание.
#include <cmath>
#include <filesystem>

#include "app.hpp"

namespace app {

using core::Command;
using core::Vec2;
using gfx::RectF;

namespace {

void endDrag(App& a) {
  a.ui.dragKind = 0;
  a.ui.dragIdx = -1;
}

void clickRecipe(App& a) {
  const core::RecipeDef& rr =
      a.ses.reg.recipes[static_cast<std::size_t>(a.ui.hoverRecipe)];
  const core::ItemDef* def = a.ses.reg.item(rr.outId);
  std::string nm = def ? def->name : rr.outId;
  core::Status st = a.ses.craftRecipe(rr.id, "workbench");
  pushMsg(a, st.ok ? "СОЗДАНО: " + nm : "НЕ ХВАТАЕТ МАТЕРИАЛОВ", 1.8f);
}

void clickBag(App& a, int idx) {
  if (a.ui.dragKind == 0) {
    if (!a.ses.inv.slots[static_cast<std::size_t>(idx)].empty()) {
      a.ui.dragKind = 1;
      a.ui.dragIdx = idx;
    }
  } else if (a.ui.dragKind == 1) {
    if (a.ui.dragIdx != idx) {
      if (!a.ses.inv.moveSlot(a.ses.reg, a.ui.dragIdx, idx))
        a.ses.inv.swapSlots(a.ui.dragIdx, idx);
    }
    endDrag(a);
  } else if (a.ui.dragKind == 2) {
    // Снятие с куклы: предмет ложится в первую свободную ячейку рюкзака.
    a.ses.unequipSlot(a.ui.dragIdx);
    endDrag(a);
  }
}

void clickDoll(App& a) {
  if (a.ui.dragKind == 0) {
    if (!a.ses.equip.slots[a.ui.hoverDoll].empty()) {
      a.ui.dragKind = 2;
      a.ui.dragIdx = a.ui.hoverDoll;
    }
  } else if (a.ui.dragKind == 1) {
    core::Status st = a.ses.equipAt(a.ui.dragIdx, a.ui.hoverDoll);
    if (!st.ok) pushMsg(a, "СЮДА ЭТО НЕ НАДЕТЬ", 1.4f);
    endDrag(a);
  } else if (a.ui.dragKind == 2 && a.ui.dragIdx == a.ui.hoverDoll) {
    endDrag(a);
  }
}

void handleUiClick(App& a) {
  if (!gfx::mousePressed(0)) return;
  if (a.ui.craftOpen && a.ui.hoverRecipe >= 0) {
    clickRecipe(a);
    return;
  }
  if (a.ui.hoverInv >= 0 && a.ui.hoverInv < a.ses.tun.bagSlots()) {
    clickBag(a, a.ui.hoverInv);
    return;
  }
  if (a.ui.hoverDoll >= 0) {
    clickDoll(a);
    return;
  }
  if (a.ui.dragKind != 0 &&
      !rnd::pointIn(rnd::invPanelRect(), a.ui.mouseX, a.ui.mouseY))
    endDrag(a);
}

void handleHotbarKeys(App& a) {
  static const int keys[9] = {gfx::K_1, gfx::K_2, gfx::K_3, gfx::K_4, gfx::K_5,
                              gfx::K_6, gfx::K_7, gfx::K_8, gfx::K_9};
  for (int i = 0; i < a.ses.tun.hotbar && i < 9; ++i)
    if (gfx::keyPressed(keys[i])) a.ses.pickHotbar(i);
}

void handleToggleKeys(App& a) {
  if (gfx::keyPressed(gfx::K_I) || gfx::keyPressed(gfx::K_TAB)) {
    a.ui.invOpen = !a.ui.invOpen;
    if (!a.ui.invOpen) {
      a.ui.craftOpen = false;
      a.ui.dragKind = 0;
      a.ui.dragIdx = -1;
    }
  }
  if (gfx::keyPressed(gfx::K_B) && !a.buildMode) {
    a.buildMode = true;
    if (!a.hintDone) {
      pushMsg(a, "B — ПОСТРОИТЬ ВЕРСТАК (6 БРЁВЕН)", 2.4f);
      a.hintDone = true;
    }
  } else if (gfx::keyPressed(gfx::K_B) && a.buildMode) {
    a.buildMode = false;
  }
  if (gfx::keyPressed(gfx::K_E)) {
    if (a.buildMode) doBuildAtCursor(a);
    else doUseStation(a);
  }
  if (gfx::keyPressed(gfx::K_F3)) a.ui.debug = !a.ui.debug;
  if (gfx::keyPressed(gfx::K_F11)) gfx::toggleFullscreen();
  if (gfx::keyPressed(gfx::K_ESC)) {
    if (a.ui.invOpen) {
      a.ui.invOpen = false;
      a.ui.craftOpen = false;
      a.ui.dragKind = 0;
      a.ui.dragIdx = -1;
    } else if (a.buildMode) {
      a.buildMode = false;
    } else {
      a.running = false;
    }
  }
}

}  // namespace

void handleInput(App& a, Command& cmd) {
  cmd = Command{};
  if (gfx::keyPressed(gfx::K_F5)) {
    std::error_code ec;
    std::filesystem::create_directories("saves", ec);
    core::Status st = a.ses.save("saves/quick.json");
    pushMsg(a, st.ok ? "ИГРА СОХРАНЕНА" : "НЕ УДАЛОСЬ СОХРАНИТЬ", 1.8f);
  }
  if (gfx::keyPressed(gfx::K_F9)) {
    core::Status st = a.ses.load("saves/quick.json");
    pushMsg(a, st.ok ? "ИГРА ЗАГРУЖЕНА" : "СОХРАНЕНИЕ НЕ НАЙДЕНО", 1.8f);
  }
  handleHotbarKeys(a);
  handleToggleKeys(a);
  if (a.ui.invOpen) {
    handleUiClick(a);
    return;
  }
  float mx = 0.f;
  float my = 0.f;
  if (gfx::keyDown(gfx::K_A) || gfx::keyDown(gfx::K_LEFT)) mx -= 1.f;
  if (gfx::keyDown(gfx::K_D) || gfx::keyDown(gfx::K_RIGHT)) mx += 1.f;
  if (gfx::keyDown(gfx::K_W) || gfx::keyDown(gfx::K_UP)) my -= 1.f;
  if (gfx::keyDown(gfx::K_S) || gfx::keyDown(gfx::K_DOWN)) my += 1.f;
  cmd.mx = mx;
  cmd.my = my;
  if (a.buildMode) {
    if (gfx::mousePressed(1)) {
      a.buildMode = false;
      pushMsg(a, "ПОСТРОЙКА ОТМЕНЕНА", 1.2f);
      return;
    }
    computeGhost(a);
    return;
  }
  cmd.chopHeld = gfx::keyDown(gfx::K_SPACE) || gfx::mouseDown(0);
  cmd.chopPressed = gfx::keyPressed(gfx::K_SPACE) || gfx::mousePressed(0);
}

}  // namespace app end
