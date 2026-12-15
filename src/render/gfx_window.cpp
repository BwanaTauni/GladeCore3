// gfx_window.cpp — выбор бэкенда окна во время работы: сценарий -> программный
// путь без окна, обычная игра -> окно raylib (если он собран в этой сборке).
#include <cstring>

#include "backends.hpp"

namespace gfx {

namespace {

bool gSoft = false;

}  // namespace

void useSoftWindow(bool on) { gSoft = on; }

void setSoftMouse(float x, float y) { gfx_soft::setMousePos(x, y); }

bool init(const char* title, int winW, int winH) {
  if (gSoft) return gfx_soft::init(title, winW, winH);
#ifdef GLADE_WITH_RAYLIB
  if (gfx_rl::init(title, winW, winH)) return true;
#endif
  gSoft = true;
  return gfx_soft::init(title, winW, winH);
}

void shutdown() {
  if (gSoft) gfx_soft::shutdown();
#ifdef GLADE_WITH_RAYLIB
  else gfx_rl::shutdown();
#endif
}

bool windowAlive() {
  if (gSoft) return gfx_soft::windowAlive();
#ifdef GLADE_WITH_RAYLIB
  return gfx_rl::windowAlive();
#else
  return false;
#endif
}

bool shouldClose() {
  if (gSoft) return gfx_soft::shouldClose();
#ifdef GLADE_WITH_RAYLIB
  return gfx_rl::shouldClose();
#else
  return true;
#endif
}

void toggleFullscreen() {
  if (gSoft) gfx_soft::toggleFullscreen();
#ifdef GLADE_WITH_RAYLIB
  else gfx_rl::toggleFullscreen();
#endif
}

void setVsync(bool on) {
  if (gSoft) gfx_soft::setVsync(on);
#ifdef GLADE_WITH_RAYLIB
  else gfx_rl::setVsync(on);
#endif
}

void pollInput() {
  if (gSoft) gfx_soft::pollInput();
#ifdef GLADE_WITH_RAYLIB
  else gfx_rl::pollInput();
#endif
}

float frameTime() {
  if (gSoft) return gfx_soft::frameTime();
#ifdef GLADE_WITH_RAYLIB
  return gfx_rl::frameTime();
#else
  return 1.f / 60.f;
#endif
}

void present() {
  if (gSoft) gfx_soft::present();
#ifdef GLADE_WITH_RAYLIB
  else gfx_rl::present();
#endif
}

bool keyDown(int k) {
  if (gSoft) return gfx_soft::keyDown(k);
#ifdef GLADE_WITH_RAYLIB
  return gfx_rl::keyDown(k);
#else
  return false;
#endif
}

bool keyPressed(int k) {
  if (gSoft) return gfx_soft::keyPressed(k);
#ifdef GLADE_WITH_RAYLIB
  return gfx_rl::keyPressed(k);
#else
  return false;
#endif
}

bool mouseDown(int button) {
  if (gSoft) return gfx_soft::mouseDown(button);
#ifdef GLADE_WITH_RAYLIB
  return gfx_rl::mouseDown(button);
#else
  return false;
#endif
}

bool mousePressed(int button) {
  if (gSoft) return gfx_soft::mousePressed(button);
#ifdef GLADE_WITH_RAYLIB
  return gfx_rl::mousePressed(button);
#else
  return false;
#endif
}

void mousePos(float& x, float& y) {
  if (gSoft) {
    gfx_soft::mousePos(x, y);
    return;
  }
#ifdef GLADE_WITH_RAYLIB
  gfx_rl::mousePos(x, y);
#else
  x = 320.f;
  y = 180.f;
#endif
}

}  // namespace gfx end
