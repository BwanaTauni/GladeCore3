// gfx_raylib.cpp — бэкенд окна на raylib 5.5: показывает буфер FHD 1920x1080
// с nearest-фильтром, центр логического кадра 640x360 и общие коды gfx::Key.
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
int gWinW = 1920;
int gWinH = 1080;
float gMouseX = 0.f;
float gMouseY = 0.f;
bool gFullscreen = false;
float gScale = 1.f;   // пикселей окна на пиксель буфера
int gOffX = 0;
int gOffY = 0;
int gTexW = 0;
int gTexH = 0;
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

// Вписать буфер (target.w x target.h) в окно: масштаб по меньшей оси,
// остаток — чёрные поля по центру.
void recomputeScale() {
  int w = GetScreenWidth();
  int h = GetScreenHeight();
  int bw = target().w > 0 ? target().w : kLogicalW;
  int bh = target().h > 0 ? target().h : kLogicalH;
  float sx = static_cast<float>(w) / static_cast<float>(bw);
  float sy = static_cast<float>(h) / static_cast<float>(bh);
  gScale = sx < sy ? sx : sy;
  if (gScale < 0.05f) gScale = 0.05f;
  gOffX = static_cast<int>(std::lround((static_cast<float>(w) - bw * gScale) * 0.5f));
  gOffY = static_cast<int>(std::lround((static_cast<float>(h) - bh * gScale) * 0.5f));
}

// Загрузить (или пересоздать при смене размера) текстуру буфера.
void ensureTexture(int bw, int bh) {
  if (gTexReady && gTexW == bw && gTexH == bh) return;
  if (gTexReady) UnloadTexture(gTex);
  ::Image fresh = GenImageColor(bw, bh, BLACK);
  gTex = LoadTextureFromImage(fresh);
  UnloadImage(fresh);
  SetTextureFilter(gTex, TEXTURE_FILTER_POINT);
  gTexW = bw;
  gTexH = bh;
  gTexReady = true;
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
  ensureTexture(target().w, target().h);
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

// Курсор: окно -> пиксель буфера -> логический кадр 640x360 (как у интерфейса).
void pollInput() {
  gLastDt = GetFrameTime();
  if (IsWindowResized()) recomputeScale();
  Vector2 m = GetMousePosition();
  float bx = (m.x - static_cast<float>(gOffX)) / gScale;
  float by = (m.y - static_cast<float>(gOffY)) / gScale;
  physToLogical(bx, by, gMouseX, gMouseY);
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
  if (!gAlive) return;
  const gfx::Image& img = canvasImage();
  if (img.w <= 0 || img.h <= 0 || img.px.empty()) return;
  ensureTexture(img.w, img.h);
  if (!gTexReady) return;
  UpdateTexture(gTex, img.px.data());
  BeginDrawing();
  ClearBackground(BLACK);
  Rectangle src{0.f, 0.f, static_cast<float>(img.w), static_cast<float>(img.h)};
  Rectangle dst{static_cast<float>(gOffX), static_cast<float>(gOffY),
                static_cast<float>(img.w) * gScale,
                static_cast<float>(img.h) * gScale};
  DrawTexturePro(gTex, src, dst, Vector2{0.f, 0.f}, 0.f, WHITE);
  EndDrawing();
}

}  // namespace gfx_rl end
