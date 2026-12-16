// gfx_window.cpp — выбор бэкенда окна: сценарий -> программный путь без окна,
// обычная игра -> окно raylib в режиме без рамки на весь рабочий стол (FHD-буфер).
#include <cstring>

#include "backends.hpp"
#ifdef GLADE_WITH_RAYLIB
#include <raylib.h>
#endif

namespace gfx {

namespace {

bool gSoft = false;

}  // namespace

void useSoftWindow(bool on) { gSoft = on; }

void setSoftMouse(float x, float y) { gfx_soft::setMousePos(x, y); }

#ifdef GLADE_WITH_RAYLIB
// Безрамочное окно на весь монитор: окно ложится в рабочий стол целиком,
// внутренний буфер остаётся FHD 1920x1080 и вписывается в окно при показе.
void fitBorderless(int winW, int winH) {
  if (!IsWindowReady()) return;
  int mon = GetCurrentMonitor();
  int mw = GetMonitorWidth(mon);
  int mh = GetMonitorHeight(mon);
  if (mw > 0 && mh > 0) {
    Vector2 mp = GetMonitorPosition(mon);
    SetWindowPosition(static_cast<int>(mp.x), static_cast<int>(mp.y));
    SetWindowSize(mw, mh);
  } else {
    SetWindowSize(winW, winH);
  }
  SetWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
  ClearWindowState(FLAG_WINDOW_TOPMOST);
}
#endif

bool init(const char* title, int winW, int winH) {
  if (gSoft) return gfx_soft::init(title, winW, winH);
#ifdef GLADE_WITH_RAYLIB
  if (!gfx_rl::init(title, winW, winH)) return false;
  fitBorderless(winW, winH);
  return true;
#else
  (void)title;
  (void)winW;
  (void)winH;
  return false;
#endif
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
  if (gSoft) {
    gfx_soft::toggleFullscreen();
    return;
  }
#ifdef GLADE_WITH_RAYLIB
  // F11: переключить безрамочный режим на весь экран и обратно в окно.
  if (IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE))
    ClearWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
  else {
    SetWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
    ClearWindowState(FLAG_WINDOW_TOPMOST);
  }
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
