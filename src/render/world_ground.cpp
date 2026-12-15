// world_ground.cpp — земля поляны (плавные пятна травы по шуму) и стебли травы.
#include <cmath>

#include "palette.hpp"
#include "world_draw.hpp"

namespace rnd {

using core::Vec2;
using gfx::Col;

namespace {

float lattice(int x, int y, int seed) {
  return core::hashF(static_cast<std::uint32_t>(x + 4096),
                     static_cast<std::uint32_t>(y + 4096),
                     static_cast<std::uint32_t>(seed + 101));
}

float vnoise(float x, float y, int seed) {
  int xi = static_cast<int>(std::floor(x));
  int yi = static_cast<int>(std::floor(y));
  float fx = x - static_cast<float>(xi);
  float fy = y - static_cast<float>(yi);
  fx = fx * fx * (3.f - 2.f * fx);
  fy = fy * fy * (3.f - 2.f * fy);
  float a = lattice(xi, yi, seed);
  float b = lattice(xi + 1, yi, seed);
  float c = lattice(xi, yi + 1, seed);
  float d = lattice(xi + 1, yi + 1, seed);
  float top = a + (b - a) * fx;
  float bot = c + (d - c) * fx;
  return top + (bot - top) * fy;
}

float grassFieldAt(float wx, float wy) {
  float big = vnoise(wx / 46.f, wy / 34.f, 3);
  float med = vnoise(wx / 17.f + 7.3f, wy / 13.f + 2.1f, 11);
  float fine = vnoise(wx / 6.f + 1.7f, wy / 5.f + 9.4f, 29);
  return big * 0.52f + med * 0.33f + fine * 0.15f;
}

Col grassColorAt(float wx, float wy) {
  float v = grassFieldAt(wx, wy);
  int idx = 1 + static_cast<int>(v * 3.6f);
  if (idx < 1) idx = 1;
  if (idx > 4) idx = 4;
  Col c = pal::kGrass[idx];
  // Редкие светлые и тёмные крапинки, привязанные к мировым координатам.
  int cx = static_cast<int>(std::floor(wx));
  int cy = static_cast<int>(std::floor(wy));
  float sp = core::hashF(static_cast<std::uint32_t>(cx + 8192),
                         static_cast<std::uint32_t>(cy + 8192), 77u);
  if (sp > 0.9935f) c = pal::kGrass[5];
  else if (sp < 0.0045f) c = pal::kGrass[0];
  return c;
}

void drawGroundPixels(const DrawCtx& c, int wx0, int wy0) {
  float camX = c.cam->pos.x - c.cam->halfW - c.cam->shake.x;
  float camY = c.cam->pos.y - c.cam->halfH - c.cam->shake.y;
  for (int y = 0; y < 360; y += 2) {
    float wy = camY + static_cast<float>(y);
    for (int x = 0; x < 640; x += 2) {
      float wx = camX + static_cast<float>(x);
      Col col = grassColorAt(wx, wy);
      gfx::writeTarget(x, y, col);
      gfx::writeTarget(x + 1, y, col);
      gfx::writeTarget(x, y + 1, col);
      gfx::writeTarget(x + 1, y + 1, col);
    }
  }
  (void)wx0;
  (void)wy0;
}

}  // namespace

void drawGround(const DrawCtx& c) {
  const core::World& w = c.ses->world;
  Vec2 camPos = c.cam->pos;
  int wx0 = static_cast<int>(std::floor(camPos.x - c.cam->halfW - 16.f));
  int wy0 = static_cast<int>(std::floor(camPos.y - c.cam->halfH - 16.f));
  (void)wx0;
  (void)wy0;
  drawGroundPixels(c, wx0, wy0);
  // Края мира: за границами поляны — тёмная земля.
  Vec2 tl = c.cam->toScreen(Vec2{0.f, 0.f});
  Vec2 br = c.cam->toScreen(Vec2{w.boundsW, w.boundsH});
  int x0 = static_cast<int>(tl.x);
  int y0 = static_cast<int>(tl.y);
  int x1 = static_cast<int>(br.x);
  int y1 = static_cast<int>(br.y);
  if (y0 > 0) gfx::rect(0, 0, 640, y0, pal::kSoil0);
  if (y1 < 360) gfx::rect(0, y1, 640, 360 - y1, pal::kSoil0);
  if (x0 > 0) gfx::rect(0, 0, x0, 360, pal::kSoil0);
  if (x1 < 640) gfx::rect(x1, 0, 640 - x1, 360, pal::kSoil0);
  for (const auto& e : w.entities) {
    if (e.type == core::ObjType::TREE && e.state == core::EntState::STANDING) {
      Vec2 s = c.cam->toScreen(e.pos);
      gfx::ellipse(static_cast<int>(s.x), static_cast<int>(s.y) + 1, 10, 5,
                   gfx::fade(pal::kSoil1, 0.55f));
      gfx::ellipse(static_cast<int>(s.x), static_cast<int>(s.y) + 1, 6, 3,
                   gfx::fade(pal::kSoil2, 0.5f));
    }
    if (e.type == core::ObjType::WORKBENCH) {
      Vec2 s = c.cam->toScreen(e.pos);
      gfx::ellipse(static_cast<int>(s.x), static_cast<int>(s.y) + 3, 15, 8,
                   gfx::fade(pal::kSoil2, 0.75f));
      gfx::ellipse(static_cast<int>(s.x), static_cast<int>(s.y) + 3, 11, 5,
                   gfx::fade(pal::kSoil3, 0.5f));
    }
  }
}

void drawGrass(const DrawCtx& c) {
  if (!c.fx) return;
  const phys::GrassField& gf = c.fx->grass;
  Vec2 camPos = c.cam->pos;
  float x0 = camPos.x - c.cam->halfW - 8.f;
  float x1 = camPos.x + c.cam->halfW + 8.f;
  float y0 = camPos.y - c.cam->halfH - 8.f;
  float y1 = camPos.y + c.cam->halfH + 12.f;
  for (const auto& st : gf.stems) {
    if (st.x < x0 || st.x > x1 || st.y < y0 || st.y > y1) continue;
    Vec2 base = c.cam->toScreen(Vec2{st.x, st.y});
    Vec2 tp = gf.tip(st);
    Vec2 tipS = c.cam->toScreen(tp);
    int shade = 2 + static_cast<int>(st.shade % 3u);
    Col col = pal::kGrass[shade];
    if (st.crush > 0.45f) col = gfx::mix(col, pal::kGrass[1], 0.45f);
    gfx::line(static_cast<int>(base.x), static_cast<int>(base.y),
              static_cast<int>(tipS.x), static_cast<int>(tipS.y), 1,
              gfx::fade(col, 0.85f));
    gfx::px(static_cast<int>(tipS.x), static_cast<int>(tipS.y),
            gfx::fade(pal::kGrass5, 0.8f));
  }
}

}  // namespace rnd end
