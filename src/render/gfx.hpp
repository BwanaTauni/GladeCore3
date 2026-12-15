#pragma once
// gfx.hpp — слой рисования GladeCore: один кадр 640x360, два бэкенда окна.
// Сцены и интерфейс зовут только gfx::*; растеризация общая (canvas.cpp),
// окно/ввод — либо raylib (Windows/Linux с GPU), либо программный (без окна).
#include <cstdint>
#include <string>
#include <vector>

#include "../core/math2d.hpp"

namespace gfx {

struct Col {
  unsigned char r = 0;
  unsigned char g = 0;
  unsigned char b = 0;
  unsigned char a = 255;
};

constexpr Col rgb(int r, int g, int b, int a = 255) {
  return Col{static_cast<unsigned char>(r), static_cast<unsigned char>(g),
             static_cast<unsigned char>(b), static_cast<unsigned char>(a)};
}

inline Col fade(Col c, float k) {
  float a = static_cast<float>(c.a) * (k < 0.f ? 0.f : (k > 1.f ? 1.f : k));
  return Col{c.r, c.g, c.b, static_cast<unsigned char>(a)};
}

inline Col scaleC(Col c, float r, float g, float b, float a = 1.f) {
  auto cl = [](float v) -> unsigned char {
    if (v < 0.f) v = 0.f;
    if (v > 255.f) v = 255.f;
    return static_cast<unsigned char>(v + 0.5f);
  };
  return Col{cl(static_cast<float>(c.r) * r), cl(static_cast<float>(c.g) * g),
             cl(static_cast<float>(c.b) * b),
             cl(static_cast<float>(c.a) * a)};
}

inline Col mix(Col a, Col b, float t) {
  if (t < 0.f) t = 0.f;
  if (t > 1.f) t = 1.f;
  auto m = [t](unsigned char x, unsigned char y) -> unsigned char {
    return static_cast<unsigned char>(static_cast<float>(x) +
                                      (static_cast<float>(y) -
                                       static_cast<float>(x)) * t);
  };
  return Col{m(a.r, b.r), m(a.g, b.g), m(a.b, b.b), m(a.a, b.a)};
}

struct RectF {
  float x = 0.f;
  float y = 0.f;
  float w = 0.f;
  float h = 0.f;
};

struct Target {
  int w = 640;
  int h = 360;
};

struct Image {
  int w = 0;
  int h = 0;
  std::vector<Col> px;
  Col at(int x, int y) const {
    if (x < 0 || y < 0 || x >= w || y >= h) return Col{};
    return px[static_cast<std::size_t>(y * w + x)];
  }
  void set(int x, int y, Col c) {
    if (x < 0 || y < 0 || x >= w || y >= h) return;
    px[static_cast<std::size_t>(y * w + x)] = c;
  }
  void resize(int nw, int nh) {
    w = nw;
    h = nh;
    px.assign(static_cast<std::size_t>(nw * nh), Col{});
  }
};

// --- клавиши (общие коды для обоих бэкендов) -----------------------------
enum Key {
  K_NONE = 0,
  K_W, K_A, K_S, K_D,
  K_UP, K_DOWN, K_LEFT, K_RIGHT,
  K_E, K_B, K_I, K_TAB, K_ESC, K_SPACE, K_F3, K_F5, K_F9, K_F11,
  K_1, K_2, K_3, K_4, K_5, K_6, K_7, K_8, K_9,
  K_COUNT
};

// --- жизненный цикл окна ---------------------------------------------------
void useSoftWindow(bool on);   // программный путь без окна (сценарии превью)
void setSoftMouse(float x, float y);  // курсор для сценариев (программный путь)
bool init(const char* title, int winW, int winH);
void shutdown();
bool windowAlive();
bool shouldClose();
void toggleFullscreen();
void setVsync(bool on);
void pollInput();
float frameTime();
void present();

// --- ввод ------------------------------------------------------------------
bool keyDown(int k);
bool keyPressed(int k);
bool mouseDown(int button);        // 0 — ЛКМ, 1 — ПКМ
bool mousePressed(int button);
void mousePos(float& x, float& y); // координаты внутреннего кадра 640x360

// --- кадр ------------------------------------------------------------------
Target& target();
void clear(Col c);
void setAdditive(bool on);
void setClip(RectF r);
void clearClip();
void px(int x, int y, Col c);
void rect(int x, int y, int w, int h, Col c);
void rectF(RectF r, Col c);
void rectLine(int x, int y, int w, int h, int t, Col c);
void line(int x0, int y0, int x1, int y1, int t, Col c);
void circle(int cx, int cy, int r, Col c);
void ring(int cx, int cy, int r, int t, Col c);
void ellipse(int cx, int cy, int rx, int ry, Col c);
void blit(const Image& img, int sx, int sy, int sw, int sh, int dx, int dy);
void tintAll(float r, float g, float b, float a);
Col readTarget(int x, int y);
void writeTarget(int x, int y, Col c);
bool exportPng(const std::string& path);
void ensureCanvas(int w, int h);
const Image& canvasImage();

}  // namespace gfx
