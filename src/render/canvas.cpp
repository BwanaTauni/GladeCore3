// canvas.cpp — общий растровый холст: логические 640x360 зумом ложатся в FHD-буфер.
// Покадровый режим phys = true (герой) рисует прямо в пикселях буфера 1920x1080.
#include "canvas_state.hpp"

#include <cmath>

namespace gfx {

namespace cv {

Canvas& state() {
  static Canvas c;
  return c;
}

void ensureCanvas(int w, int h) {
  Canvas& c = state();
  if (c.fb.w != w || c.fb.h != h) c.fb.resize(w, h);
}

void blendPx(int x, int y, Col col) {
  Canvas& c = state();
  if (x < 0 || y < 0 || x >= c.fb.w || y >= c.fb.h) return;
  if (c.hasClip) {
    int cx = static_cast<int>(c.clip.x);
    int cy = static_cast<int>(c.clip.y);
    if (x < cx || y < cy || x >= cx + static_cast<int>(c.clip.w) ||
        y >= cy + static_cast<int>(c.clip.h))
      return;
  }
  Col& d = c.fb.px[static_cast<std::size_t>(y * c.fb.w + x)];
  if (col.a == 255 && !c.additive) {
    d = col;
    return;
  }
  if (col.a == 0) return;
  float k = static_cast<float>(col.a) / 255.f;
  if (c.additive) {
    d.r = addClamp(d.r, static_cast<unsigned char>(col.r * k));
    d.g = addClamp(d.g, static_cast<unsigned char>(col.g * k));
    d.b = addClamp(d.b, static_cast<unsigned char>(col.b * k));
    d.a = 255;
    return;
  }
  d.r = static_cast<unsigned char>(d.r + (col.r - d.r) * k);
  d.g = static_cast<unsigned char>(d.g + (col.g - d.g) * k);
  d.b = static_cast<unsigned char>(d.b + (col.b - d.b) * k);
  d.a = 255;
}

int toBufX(float v) {
  Canvas& c = state();
  if (c.phys) return static_cast<int>(std::lround(v));
  return c.offX + static_cast<int>(std::lround(v * c.zoom));
}

int toBufY(float v) {
  Canvas& c = state();
  if (c.phys) return static_cast<int>(std::lround(v));
  return c.offY + static_cast<int>(std::lround(v * c.zoom));
}

// Заливка в координатах кадра (логических либо физических при phys = true).
void fillRect(int x, int y, int w, int h, Col c) {
  if (w <= 0 || h <= 0) return;
  int x0 = toBufX(static_cast<float>(x));
  int y0 = toBufY(static_cast<float>(y));
  int x1 = toBufX(static_cast<float>(x + w));
  int y1 = toBufY(static_cast<float>(y + h));
  for (int j = y0; j < y1; ++j)
    for (int i = x0; i < x1; ++i) blendPx(i, j, c);
}

}  // namespace cv

// Буфер w x h; зум = сколько пикселей буфера на логический пиксель 640x360;
// поля центрируют кадр, если буфер не кратен логическому размеру.
void configureCanvas(int w, int h) {
  if (w < kLogicalW) w = kLogicalW;
  if (h < kLogicalH) h = kLogicalH;
  Target& t = target();
  t.w = w;
  t.h = h;
  cv::Canvas& c = cv::state();
  float zx = static_cast<float>(w) / static_cast<float>(kLogicalW);
  float zy = static_cast<float>(h) / static_cast<float>(kLogicalH);
  c.zoom = zx < zy ? zx : zy;
  float fx = (static_cast<float>(w) - static_cast<float>(kLogicalW) * c.zoom) * 0.5f;
  float fy = (static_cast<float>(h) - static_cast<float>(kLogicalH) * c.zoom) * 0.5f;
  c.offX = static_cast<int>(std::lround(fx));
  c.offY = static_cast<int>(std::lround(fy));
  cv::ensureCanvas(w, h);
}

Target& target() {
  static Target t{1920, 1080};
  return t;
}

void ensureCanvas(int w, int h) { cv::ensureCanvas(w, h); }

const Image& canvasImage() { return cv::state().fb; }

float zoom() { return cv::state().zoom; }

void logicalToPhys(float lx, float ly, float& px, float& py) {
  px = static_cast<float>(cv::toBufX(lx));
  py = static_cast<float>(cv::toBufY(ly));
}

void physToLogical(float px, float py, float& lx, float& ly) {
  cv::Canvas& c = cv::state();
  if (c.phys || c.zoom <= 0.f) { lx = px; ly = py; return; }
  lx = (px - static_cast<float>(c.offX)) / c.zoom;
  ly = (py - static_cast<float>(c.offY)) / c.zoom;
}

void beginPhysical() { cv::state().phys = true; }

void endPhysical() { cv::state().phys = false; }

void clear(Col c) {
  cv::ensureCanvas(target().w, target().h);
  for (auto& p : cv::state().fb.px) p = c;
}

void setAdditive(bool on) { cv::state().additive = on; }

void setClip(RectF r) {
  cv::Canvas& c = cv::state();
  float x0 = 0.f, y0 = 0.f, x1 = 0.f, y1 = 0.f;
  logicalToPhys(r.x, r.y, x0, y0);
  logicalToPhys(r.x + r.w, r.y + r.h, x1, y1);
  c.clip = RectF{x0, y0, x1 - x0, y1 - y0};
  c.hasClip = true;
}

void clearClip() { cv::state().hasClip = false; }

void px(int x, int y, Col c) { cv::fillRect(x, y, 1, 1, c); }

void rect(int x, int y, int w, int h, Col c) { cv::fillRect(x, y, w, h, c); }

void rectF(RectF r, Col c) {
  rect(static_cast<int>(std::floor(r.x)), static_cast<int>(std::floor(r.y)),
       static_cast<int>(std::ceil(r.w)), static_cast<int>(std::ceil(r.h)), c);
}

void rectLine(int x, int y, int w, int h, int t, Col c) {
  if (t <= 0) return;
  rect(x, y, w, t, c);
  rect(x, y + h - t, w, t, c);
  rect(x, y, t, h, c);
  rect(x + w - t, y, t, h, c);
}

void line(int x0, int y0, int x1, int y1, int t, Col c) {
  int dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int err = dx + dy, guard = 0;
  while (guard++ < 8192) {
    rect(x0 - t / 2, y0 - t / 2, t, t, c);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

void circle(int cx, int cy, int r, Col c) {
  if (r <= 0) return;
  int r2 = r * r;
  for (int j = -r; j <= r; ++j)
    for (int i = -r; i <= r; ++i) if (i * i + j * j <= r2) px(cx + i, cy + j, c);
}

void ring(int cx, int cy, int r, int t, Col c) {
  if (r <= 0 || t <= 0) return;
  int ro = r * r, ri = (r - t) * (r - t);
  for (int j = -r; j <= r; ++j)
    for (int i = -r; i <= r; ++i) {
      int d2 = i * i + j * j;
      if (d2 <= ro && d2 > ri) px(cx + i, cy + j, c);
    }
}

void ellipse(int cx, int cy, int rx, int ry, Col c) {
  if (rx <= 0 || ry <= 0) return;
  for (int j = -ry; j <= ry; ++j) {
    float k = 1.f - static_cast<float>(j * j) / static_cast<float>(ry * ry);
    if (k < 0.f) continue;
    int span = static_cast<int>(static_cast<float>(rx) * std::sqrt(k));
    for (int i = -span; i <= span; ++i) px(cx + i, cy + j, c);
  }
}

void blit(const Image& img, int sx, int sy, int sw, int sh, int dx, int dy) {
  if (sw <= 0 || sh <= 0) return;
  for (int j = 0; j < sh; ++j)
    for (int i = 0; i < sw; ++i) {
      Col c = img.at(sx + i, sy + j);
      if (c.a != 0) px(dx + i, dy + j, c);
    }
}

void tintAll(float r, float g, float b, float a) {
  if (a < 0.f) a = 0.f;
  if (a > 1.f) a = 1.f;
  for (auto& d : cv::state().fb.px) {
    float dr = static_cast<float>(d.r), dg = static_cast<float>(d.g);
    float db = static_cast<float>(d.b);
    d.r = static_cast<unsigned char>(dr + (dr * r - dr) * a);
    d.g = static_cast<unsigned char>(dg + (dg * g - dg) * a);
    d.b = static_cast<unsigned char>(db + (db * b - db) * a);
  }
}

Col readTarget(int x, int y) { return cv::state().fb.at(x, y); }

void writeTarget(int x, int y, Col c) {
  const Image& fb = cv::state().fb;
  if (x < 0 || y < 0 || x >= fb.w || y >= fb.h) return;
  cv::state().fb.px[static_cast<std::size_t>(y * fb.w + x)] = c;
}

// Логический блок без смешивания (земля поляны): сразу в пиксели буфера.
void writeBlock(int x, int y, int w, int h, Col c) {
  if (w <= 0 || h <= 0) return;
  Image& fb = cv::state().fb;
  int x0 = cv::toBufX(static_cast<float>(x));
  int y0 = cv::toBufY(static_cast<float>(y));
  int x1 = cv::toBufX(static_cast<float>(x + w));
  int y1 = cv::toBufY(static_cast<float>(y + h));
  if (x0 < 0) x0 = 0;
  if (y0 < 0) y0 = 0;
  if (x1 > fb.w) x1 = fb.w;
  if (y1 > fb.h) y1 = fb.h;
  for (int j = y0; j < y1; ++j)
    for (int i = x0; i < x1; ++i) fb.px[static_cast<std::size_t>(j * fb.w + i)] = c;
}

}  // namespace gfx end
