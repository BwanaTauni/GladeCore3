// gfx_raylib.cpp — бэкенд окна на raylib 5.5: показывает общий холст 640x360
// с целым масштабом и nearest-фильтром, переводит ввод в общие коды gfx::Key.
#include "backends.hpp"

#include <raylib.h>

#include <cmath>
#include <cstring>

namespace gfx_rl {

using namespace gfx;

namespace {

Texture2D gTex{};
bool gAlive = false;
bool gTexReady = false;
int gWinW = 1280;
int gWinH = 720;
float gMouseX = 0.f;
float gMouseY = 0.f;
bool gFullscreen = false;
int gScale = 2;
int gOffX = 0;
int gOffY = 0;
float gLastDt = 1.f / 60.f;

int mapKey(int k) {
  switch (k) {
    case K_W: return KEY_W;
    case K_A: return KEY_A;
    case K_S: return KEY_S;
    case K_D: return KEY_D;
    case K_UP: return KEY_UP;
    case K_DOWN: return KEY_DOWN;
    case K_LEFT: return KEY_LEFT;
    case K_RIGHT: return KEY_RIGHT;
    case K_E: return KEY_E;
    case K_B: return KEY_B;
    case K_I: return KEY_I;
    case K_TAB: return KEY_TAB;
    case K_ESC: return KEY_ESCAPE;
    case K_SPACE: return KEY_SPACE;
    case K_F3: return KEY_F3;
    case K_F5: return KEY_F5;
    case K_F9: return KEY_F9;
    case K_F11: return KEY_F11;
    case K_1: return KEY_ONE;
    case K_2: return KEY_TWO;
    case K_3: return KEY_THREE;
    case K_4: return KEY_FOUR;
    case K_5: return KEY_FIVE;
    case K_6: return KEY_SIX;
    case K_7: return KEY_SEVEN;
    case K_8: return KEY_EIGHT;
    case K_9: return KEY_NINE;
    default: return KEY_NULL;
  }
}

void recomputeScale() {
  int w = GetScreenWidth();
  int h = GetScreenHeight();
  int s = w / 640;
  int sy = h / 360;
  if (sy < s) s = sy;
  if (s < 1) s = 1;
  gScale = s;
  gOffX = (w - 640 * s) / 2;
  gOffY = (h - 360 * s) / 2;
}

}  // namespace

bool init(const char* title, int winW, int winH) {
  gWinW = winW;
  gWinH = winH;
  SetTraceLogLevel(LOG_WARNING);
  SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
  InitWindow(winW, winH, title);
  if (!IsWindowReady()) return false;
  SetTargetFPS(144);
  ::Image fresh = GenImageColor(640, 360, BLACK);
  gTex = LoadTextureFromImage(fresh);
  UnloadImage(fresh);
  SetTextureFilter(gTex, TEXTURE_FILTER_POINT);
  gTexReady = true;
  gAlive = true;
  recomputeScale();
  return true;
}

void shutdown() {
  if (gTexReady) {
    UnloadTexture(gTex);
    gTexReady = false;
  }
  if (gAlive) CloseWindow();
  gAlive = false;
}

bool windowAlive() { return gAlive && IsWindowReady(); }

bool shouldClose() { return WindowShouldClose() != 0; }

void toggleFullscreen() {
  ToggleFullscreen();
  gFullscreen = !gFullscreen;
  recomputeScale();
}

void setVsync(bool on) { if (on) SetWindowState(FLAG_VSYNC_HINT); }

void pollInput() {
  gLastDt = GetFrameTime();
  if (IsWindowResized()) recomputeScale();
  Vector2 m = GetMousePosition();
  gMouseX = (m.x - static_cast<float>(gOffX)) / static_cast<float>(gScale);
  gMouseY = (m.y - static_cast<float>(gOffY)) / static_cast<float>(gScale);
}

float frameTime() {
  float dt = gLastDt;
  if (dt <= 0.f || dt > 0.25f) dt = 0.25f;
  return dt;
}

bool keyDown(int k) {
  int rk = mapKey(k);
  return rk != KEY_NULL && IsKeyDown(rk);
}

bool keyPressed(int k) {
  int rk = mapKey(k);
  return rk != KEY_NULL && IsKeyPressed(rk);
}

bool mouseDown(int button) {
  int rb = button == 0 ? MOUSE_BUTTON_LEFT : MOUSE_BUTTON_RIGHT;
  return IsMouseButtonDown(rb);
}

bool mousePressed(int button) {
  int rb = button == 0 ? MOUSE_BUTTON_LEFT : MOUSE_BUTTON_RIGHT;
  return IsMouseButtonPressed(rb);
}

void mousePos(float& x, float& y) {
  x = gMouseX;
  y = gMouseY;
}

void present() {
  if (!gAlive || !gTexReady) return;
  const gfx::Image& img = canvasImage();
  if (img.w != 640 || img.h != 360 || img.px.empty()) return;
  UpdateTexture(gTex, img.px.data());
  BeginDrawing();
  ClearBackground(BLACK);
  Rectangle src{0.f, 0.f, 640.f, 360.f};
  Rectangle dst{static_cast<float>(gOffX), static_cast<float>(gOffY),
                640.f * static_cast<float>(gScale),
                360.f * static_cast<float>(gScale)};
  DrawTexturePro(gTex, src, dst, Vector2{0.f, 0.f}, 0.f, WHITE);
  EndDrawing();
}

}  // namespace gfx_rl end
