// proc_shapes.cpp — процедурные фигуры, иконки предметов и небесные значки.
#include "proc_shapes.hpp"

#include <cmath>

#include "../core/rng.hpp"

namespace rnd {

using gfx::Col;
using gfx::rgb;

namespace {

void iconLog(int x, int y) {
  gfx::rect(x + 2, y + 6, 12, 5, pal::kWood2);
  gfx::rect(x + 2, y + 6, 12, 1, pal::kWood4);
  gfx::rect(x + 2, y + 10, 12, 1, pal::kWood1);
  gfx::circle(x + 3, y + 8, 2, pal::kWood5);
  gfx::circle(x + 3, y + 8, 1, pal::kWood3);
  gfx::circle(x + 13, y + 8, 2, pal::kWood3);
}

void iconAxe(int x, int y) {
  gfx::rect(x + 7, y + 3, 2, 11, pal::kWood3);
  gfx::rect(x + 7, y + 3, 1, 11, pal::kWood4);
  gfx::rect(x + 9, y + 2, 5, 5, pal::kSoil4);
  gfx::rect(x + 9, y + 2, 5, 1, pal::kLinen1);
  gfx::rect(x + 11, y + 5, 3, 2, pal::kSoil3);
  gfx::px(x + 14, y + 3, pal::kLinen1);
}

void iconHelmet(int x, int y) {
  gfx::rect(x + 3, y + 4, 10, 5, pal::kWood3);
  gfx::rect(x + 4, y + 3, 8, 1, pal::kWood4);
  gfx::rect(x + 2, y + 8, 12, 2, pal::kWood2);
  gfx::rect(x + 5, y + 7, 2, 2, pal::kWood0);
  gfx::rect(x + 9, y + 7, 2, 2, pal::kWood0);
  gfx::rect(x + 3, y + 4, 10, 1, pal::kWood5);
}

void iconArmor(int x, int y) {
  gfx::rect(x + 3, y + 3, 10, 10, pal::kWood2);
  gfx::rect(x + 2, y + 4, 2, 3, pal::kWood3);
  gfx::rect(x + 12, y + 4, 2, 3, pal::kWood3);
  gfx::rect(x + 6, y + 3, 4, 2, pal::kWood0);
  gfx::rect(x + 3, y + 9, 10, 1, pal::kWood1);
  gfx::rect(x + 7, y + 6, 2, 4, pal::kWood4);
}

void iconGloves(int x, int y) {
  gfx::rect(x + 4, y + 6, 9, 6, pal::kLinen0);
  gfx::rect(x + 4, y + 6, 9, 1, pal::kLinen1);
  gfx::rect(x + 4, y + 11, 9, 1, pal::kLinen0);
  for (int i = 0; i < 4; ++i) gfx::rect(x + 4 + i * 2, y + 3, 1, 3, pal::kLinen1);
  gfx::rect(x + 12, y + 7, 2, 3, pal::kLinen0);
}

void iconBoots(int x, int y) {
  gfx::rect(x + 4, y + 3, 4, 7, pal::kWood2);
  gfx::rect(x + 8, y + 9, 5, 4, pal::kWood1);
  gfx::rect(x + 4, y + 11, 9, 2, pal::kWood0);
  gfx::rect(x + 4, y + 3, 4, 1, pal::kWood4);
  gfx::rect(x + 10, y + 9, 3, 1, pal::kWood3);
}

void iconRing(int x, int y) {
  gfx::ring(x + 8, y + 9, 4, 2, pal::kCopper1);
  gfx::px(x + 6, y + 6, pal::kCopper2);
  gfx::px(x + 10, y + 5, pal::kCopper2);
  gfx::rect(x + 7, y + 3, 2, 2, pal::kCopper2);
}

void iconAmulet(int x, int y) {
  gfx::line(x + 3, y + 3, x + 8, y + 7, 1, pal::kCopper1);
  gfx::line(x + 13, y + 3, x + 8, y + 7, 1, pal::kCopper1);
  gfx::circle(x + 8, y + 10, 3, pal::kAmber0);
  gfx::circle(x + 8, y + 10, 2, pal::kAmber1);
  gfx::px(x + 7, y + 8, pal::kLinen1);
}

void iconFists(int x, int y) {
  gfx::rect(x + 4, y + 5, 8, 7, pal::kSkin1);
  gfx::rect(x + 4, y + 5, 8, 2, pal::kSkin2);
  gfx::rect(x + 4, y + 11, 8, 1, pal::kSkin0);
  for (int i = 0; i < 3; ++i)
    gfx::rect(x + 5 + i * 2, y + 8, 1, 3, pal::kSkin0);
}

}  // namespace

float hash01(int x, int y, int seed) {
  return core::hashF(static_cast<std::uint32_t>(x + 1024),
                     static_cast<std::uint32_t>(y + 1024),
                     static_cast<std::uint32_t>(seed + 7777));
}

void drawItemIcon(const std::string& shape, int x, int y) {
  if (shape == "log") iconLog(x, y);
  else if (shape == "axe") iconAxe(x, y);
  else if (shape == "helmet") iconHelmet(x, y);
  else if (shape == "armor") iconArmor(x, y);
  else if (shape == "gloves") iconGloves(x, y);
  else if (shape == "boots") iconBoots(x, y);
  else if (shape == "ring") iconRing(x, y);
  else if (shape == "amulet") iconAmulet(x, y);
  else iconFists(x, y);
}

void drawSkyIcon(float hour, int x, int y) {
  bool night = hour >= 20.f || hour < 5.f;
  if (night) {
    gfx::circle(x + 8, y + 8, 5, pal::kGlowCold);
    gfx::circle(x + 10, y + 7, 5, pal::kUiBg);
    gfx::px(x + 5, y + 6, pal::kUiText);
    gfx::px(x + 4, y + 11, pal::kUiText);
  } else {
    gfx::circle(x + 8, y + 8, 4, pal::kAmber1);
    gfx::circle(x + 8, y + 8, 2, pal::kAmber0);
    static const int dx[8] = {0, 0, 6, -6, 5, -5, 5, -5};
    static const int dy[8] = {-6, 6, 0, 0, 5, 5, -5, -5};
    for (int i = 0; i < 8; ++i) gfx::px(x + 8 + dx[i], y + 8 + dy[i], pal::kAmber1);
  }
}

void drawBlob(int cx, int cy, int r, Col c, int seed, bool speckle) {
  int r2 = r * r;
  for (int j = -r; j <= r; ++j) {
    for (int i = -r; i <= r; ++i) {
      int d2 = i * i + j * j;
      if (d2 > r2) continue;
      if (speckle && hash01(cx + i, cy + j, seed) < 0.07f) continue;
      float edge = static_cast<float>(d2) / static_cast<float>(r2);
      Col cc = c;
      if (edge > 0.72f && speckle) cc = gfx::scaleC(c, 0.82f, 0.82f, 0.82f);
      gfx::px(cx + i, cy + j, cc);
    }
  }
}

void drawShadowEllipse(int cx, int cy, int rx, int ry, Col shadow,
                       float strength) {
  gfx::ellipse(cx, cy, rx, ry, gfx::fade(shadow, strength));
}

}  // namespace rnd end
