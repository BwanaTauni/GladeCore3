// gfx_soft.cpp — программный бэкенд окна: без монитора, клавиш и видеокарты.
// Кадр рисуется в память (canvas.cpp); события ввода задают сценарии.
#include "backends.hpp"

namespace gfx_soft {

namespace {
bool gAlive = false;
float gMouseX = 320.f;
float gMouseY = 180.f;
}  // namespace

bool init(const char* title, int winW, int winH) {
  (void)title;
  (void)winW;
  (void)winH;
  gAlive = true;
  return true;
}

void shutdown() { gAlive = false; }

bool windowAlive() { return gAlive; }

bool shouldClose() { return !gAlive; }

void toggleFullscreen() {}

void setVsync(bool on) { (void)on; }

void pollInput() {}

float frameTime() { return 1.f / 60.f; }

void present() {}

bool keyDown(int k) {
  (void)k;
  return false;
}

bool keyPressed(int k) {
  (void)k;
  return false;
}

bool mouseDown(int button) {
  (void)button;
  return false;
}

bool mousePressed(int button) {
  (void)button;
  return false;
}

void mousePos(float& x, float& y) {
  x = gMouseX;
  y = gMouseY;
}

void setMousePos(float x, float y) {
  gMouseX = x;
  gMouseY = y;
}

}  // namespace gfx_soft end
