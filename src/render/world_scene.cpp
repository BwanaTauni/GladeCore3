// world_scene.cpp — сборка кадра мира: частицы, свет и Y-сортировка объектов.
#include <cmath>
#include <vector>

#include "palette.hpp"
#include "proc_shapes.hpp"
#include "sky.hpp"
#include "world_draw.hpp"

namespace rnd {

using core::EntState;
using core::ObjType;
using core::Vec2;
using gfx::Col;

namespace {

void drawParticleOne(const DrawCtx& c, const phys::Particle& p, int x, int y,
                     float k) {
  switch (p.type) {
    case phys::PType::LEAF: {
      Col col = (p.tone == 0) ? pal::kLeaf4 : pal::kLeaf5;
      if (p.landed) col = gfx::mix(col, pal::kSoil2, 0.5f);
      gfx::rect(x, y, 2, 1, gfx::fade(col, 0.5f + 0.5f * k));
      if (p.landed) gfx::px(x + 1, y, gfx::fade(pal::kLeaf2, 0.7f));
      break;
    }
    case phys::PType::CHIP:
      gfx::px(x, y, gfx::fade(p.tone == 0 ? pal::kWood5 : pal::kWood3,
                              0.6f + 0.4f * k));
      gfx::px(x + 1, y, gfx::fade(pal::kWood4, 0.5f + 0.3f * k));
      break;
    case phys::PType::DUST:
      gfx::ellipse(x, y, static_cast<int>(p.size) + 1, static_cast<int>(p.size),
                   gfx::fade(pal::kSoil3, 0.35f * k));
      break;
    case phys::PType::SPARK:
      gfx::px(x, y, gfx::fade(pal::kAmber1, k));
      gfx::px(x + 1, y + 1, gfx::fade(pal::kAmber0, 0.6f * k));
      break;
    case phys::PType::FIREFLY: {
      float gl = 0.55f + 0.45f * std::sin(c.time * 3.1f + p.spin);
      gfx::setAdditive(true);
      gfx::circle(x, y, 1, gfx::fade(pal::kGlowFly, 0.75f * gl * k));
      gfx::setAdditive(false);
      gfx::px(x, y, pal::kUiText);
      break;
    }
  }
}

}  // namespace

void drawParticles(const DrawCtx& c) {
  if (!c.fx) return;
  for (const auto& p : c.fx->particles.items) {
    Vec2 s = c.cam->toScreen(p.pos);
    float k = p.maxLife > 0.f ? p.life / p.maxLife : 0.f;
    if (k < 0.f) k = 0.f;
    if (k > 1.f) k = 1.f;
    drawParticleOne(c, p, static_cast<int>(s.x), static_cast<int>(s.y), k);
  }
}

void drawLights(const DrawCtx& c) {
  const core::GameSession& ses = *c.ses;
  LightState ls = lightAtHour(ses.hourOfDay());
  float night = ls.night;
  if (night > 0.03f) {
    // Тёплое пятно верстака.
    for (const auto& e : ses.world.entities) {
      if (e.type != ObjType::WORKBENCH) continue;
      const core::ObjDef* def = ses.reg.object("workbench");
      float r = (def && def->lampRadius > 0.f) ? def->lampRadius : 46.f;
      float flick = 1.f - 0.12f * (0.5f + 0.5f * std::sin(c.time * 9.f));
      Vec2 s = c.cam->toScreen(Vec2{e.pos.x, e.pos.y - 10.f});
      gfx::setAdditive(true);
      int ri = static_cast<int>(r * 0.55f * flick);
      for (int j = -ri; j <= ri; j += 2) {
        for (int i = -ri; i <= ri; i += 2) {
          float d = std::sqrt(static_cast<float>(i * i + j * j));
          if (d > r * 0.55f) continue;
          float k = (1.f - d / (r * 0.55f)) * 0.30f * night * flick;
          gfx::rect(static_cast<int>(s.x) + i, static_cast<int>(s.y) + j, 2, 2,
                    gfx::fade(pal::kLampWarm, k));
        }
      }
      gfx::setAdditive(false);
    }
    // Свечение игрока (мягкий ореол, чтобы не терялся в темноте).
    Vec2 ps = c.cam->toScreen(ses.player.pos);
    gfx::setAdditive(true);
    for (int j = -14; j <= 14; j += 2) {
      for (int i = -10; i <= 10; i += 2) {
        float d = std::sqrt(static_cast<float>(i * i + j * j));
        if (d > 14.f) continue;
        float k = (1.f - d / 14.f) * 0.10f * night;
        gfx::rect(static_cast<int>(ps.x) + i, static_cast<int>(ps.y) - 8 + j, 2, 2,
                  gfx::fade(pal::kGlowWarm, k));
      }
    }
    gfx::setAdditive(false);
  }
}

namespace {

struct SortItem {
  float y;
  int kind;  // 0 — сущность, 1 — игрок, 2 — призрак
  int idx;
};

bool itemLess(const SortItem& a, const SortItem& b) { return a.y < b.y; }

void drawSorted(const DrawCtx& c) {
  const core::World& w = c.ses->world;
  std::vector<SortItem> order;
  order.reserve(w.entities.size() + 2);
  for (std::size_t i = 0; i < w.entities.size(); ++i)
    order.push_back(SortItem{w.entities[i].pos.y, 0, static_cast<int>(i)});
  order.push_back(SortItem{c.ses->player.pos.y, 1, -1});
  if (c.ghostOn) order.push_back(SortItem{c.ghost.y, 2, -1});
  for (std::size_t i = 1; i < order.size(); ++i) {
    SortItem cur = order[i];
    std::size_t j = i;
    while (j > 0 && itemLess(cur, order[j - 1])) {
      order[j] = order[j - 1];
      --j;
    }
    order[j] = cur;
  }
  for (const auto& it : order) {
    if (it.kind == 1) {
      drawPlayer(c);
    } else if (it.kind == 2) {
      drawGhost(c);
    } else {
      const core::Entity& e = w.entities[static_cast<std::size_t>(it.idx)];
      if (e.type == ObjType::TREE && e.state == EntState::STUMP) drawStump(c, e);
      else if (e.type == ObjType::TREE) drawTree(c, e);
      else if (e.type == ObjType::STUMP) drawStump(c, e);
      else if (e.type == ObjType::WORKBENCH) drawWorkbench(c, e);
      else drawDrop(c, e);
    }
  }
}

}  // namespace

void drawWorld(const DrawCtx& c) {
  if (!c.ses || !c.cam) return;
  drawGround(c);
  drawGrass(c);
  drawSorted(c);
  drawParticles(c);
  LightState ls = lightAtHour(c.ses->hourOfDay());
  gfx::tintAll(static_cast<float>(ls.ambient.r) / 255.f,
               static_cast<float>(ls.ambient.g) / 255.f,
               static_cast<float>(ls.ambient.b) / 255.f, 0.85f);
  drawLights(c);
}

}  // namespace rnd end
