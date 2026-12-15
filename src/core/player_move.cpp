// player_move.cpp — движение игрока: нормализация, скольжение по кругам, границы.
#include <cmath>

#include "math2d.hpp"
#include "player.hpp"
#include "world.hpp"

namespace core {

namespace {

Vec2 slideAgainst(Vec2 pos, Vec2 vel, float r, const World& w) {
  Vec2 p = pos;
  for (int iter = 0; iter < 4; ++iter) {
    bool hit = false;
    for (const auto& e : w.entities) {
      if (!w.isSolid(e)) continue;
      Vec2 d = p - e.pos;
      float dl = len(d);
      float minD = r + e.radius;
      if (dl >= minD || dl < 1e-5f) continue;
      Vec2 n = d * (1.f / dl);
      p = e.pos + n * minD;
      float vn = dot(vel, n);
      if (vn < 0.f) vel = vel - n * vn;
      hit = true;
    }
    if (!hit) break;
  }
  return p;
}

void clampToBounds(Vec2& p, float r, const World& w) {
  float x0 = w.margin + r;
  float y0 = w.margin + r;
  float x1 = w.boundsW - w.margin - r;
  float y1 = w.boundsH - w.margin - r;
  p = clampBox(p, x0, y0, x1, y1);
  if (!finite2(p)) p = Vec2{w.boundsW * 0.5f, w.boundsH * 0.5f};
}

}  // namespace

void Player::reset() {
  pos = Vec2{640.f, 500.f};
  vel = Vec2{0.f, 0.f};
  facing = Vec2{0.f, -1.f};
  walkPhase = 0.f;
  moved = 0.f;
  swinging = false;
  swingT = 0.f;
  swingCd = 0.f;
  swingApplied = false;
  swingTargetId = -1;
  hitFlash = 0.f;
  breathT = 0.f;
}

void movePlayer(Player& pl, Vec2 wish, float dt, const World& w,
                float moveSpeed) {
  Vec2 dir = norm(wish);
  Vec2 vel = dir * moveSpeed;
  Vec2 before = pl.pos;
  Vec2 p = before + vel * dt;
  p = slideAgainst(p, vel, pl.radius, w);
  clampToBounds(p, pl.radius, w);
  pl.vel = vel;
  pl.pos = p;
  float step = dist(before, p);
  pl.moved += step;
  if (len(dir) > 1e-4f) pl.facing = dir;
  float stride = 12.f;
  pl.walkPhase += step / stride;
  if (pl.walkPhase > 1.f) pl.walkPhase -= std::floor(pl.walkPhase);
}

}  // namespace core
