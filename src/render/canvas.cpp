// canvas.cpp — общий растровый холст 640x360: примитивы, блит, доступ к пикселям.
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

}  // namespace cv

Target& target() {
  static Target t{640, 360};
  return t;
}

void ensureCanvas(int w, int h) { cv::ensureCanvas(w, h); }

const Image& canvasImage() { return cv::state().fb; }

void clear(Col c) {
  cv::ensureCanvas(target().w, target().h);
  for (auto& p : cv::state().fb.px) p = c;
}

void setAdditive(bool on) { cv::state().additive = on; }

void setClip(RectF r) {
  cv::state().clip = r;
  cv::state().hasClip = true;
}

void clearClip() { cv::state().hasClip = false; }

void px(int x, int y, Col c) { cv::blendPx(x, y, c); }

void rect(int x, int y, int w, int h, Col c) {
  if (w <= 0 || h <= 0) return;
  for (int j = y; j < y + h; ++j)
    for (int i = x; i < x + w; ++i) cv::blendPx(i, j, c);
}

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
  int err = dx + dy;
  int guard = 0;
  while (guard++ < 8192) {
    rect(x0 - t / 2, y0 - t / 2, t, t, c);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) {
      err += dy;
      x0 += sx;
    }
    if (e2 <= dx) {
      err += dx;
      y0 += sy;
    }
  }
}

void circle(int cx, int cy, int r, Col c) {
  if (r <= 0) return;
  int r2 = r * r;
  for (int j = -r; j <= r; ++j)
    for (int i = -r; i <= r; ++i)
      if (i * i + j * j <= r2) cv::blendPx(cx + i, cy + j, c);
}

void ring(int cx, int cy, int r, int t, Col c) {
  if (r <= 0 || t <= 0) return;
  int ro = r * r;
  int ri = (r - t) * (r - t);
  for (int j = -r; j <= r; ++j)
    for (int i = -r; i <= r; ++i) {
      int d2 = i * i + j * j;
      if (d2 <= ro && d2 > ri) cv::blendPx(cx + i, cy + j, c);
    }
}

void ellipse(int cx, int cy, int rx, int ry, Col c) {
  if (rx <= 0 || ry <= 0) return;
  for (int j = -ry; j <= ry; ++j) {
    float k = 1.f - static_cast<float>(j * j) / static_cast<float>(ry * ry);
    if (k < 0.f) continue;
    int span = static_cast<int>(static_cast<float>(rx) * std::sqrt(k));
    for (int i = -span; i <= span; ++i) cv::blendPx(cx + i, cy + j, c);
  }
}

void blit(const Image& img, int sx, int sy, int sw, int sh, int dx, int dy) {
  if (sw <= 0 || sh <= 0) return;
  for (int j = 0; j < sh; ++j)
    for (int i = 0; i < sw; ++i) {
      Col c = img.at(sx + i, sy + j);
      if (c.a == 0) continue;
      cv::blendPx(dx + i, dy + j, c);
    }
}

void tintAll(float r, float g, float b, float a) {
  if (a < 0.f) a = 0.f;
  if (a > 1.f) a = 1.f;
  for (auto& d : cv::state().fb.px) {
    float dr = static_cast<float>(d.r);
    float dg = static_cast<float>(d.g);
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

}  // namespace gfx end
