// grass.cpp — детерминированное хеш-поле травы и пружина изгиба (k=55, демпфер 7).
#include "grass.hpp"

#include <cmath>

namespace phys {

using core::Vec2;

namespace {

constexpr float kSpring = 55.f;
constexpr float kDamp = 7.f;
constexpr float kAgentRadius = 5.f;
constexpr float kCrushRadius = 60.f;

GrassStem makeStem(uint32_t i, uint32_t seed, float w, float h) {
  GrassStem s;
  uint32_t hx = core::hash2(i, 17u, seed);
  uint32_t hy = core::hash2(i, 91u, seed ^ 0x9E3779B9u);
  uint32_t hh = core::hash2(i, 53u, seed + 7u);
  s.x = w * (static_cast<float>(hx & 0xFFFFFFu) / 16777216.f);
  s.y = h * (static_cast<float>(hy & 0xFFFFFFu) / 16777216.f);
  s.h = 3.f + 3.f * static_cast<float>(hh & 0xFFu) / 255.f;
  s.lean = -0.6f + 1.2f * static_cast<float>((hh >> 8) & 0xFFu) / 255.f;
  s.shade = static_cast<uint8_t>(core::hash2(i, 7u, seed) % 5u);
  s.bend = Vec2{0.f, 0.f};
  s.vel = Vec2{0.f, 0.f};
  s.crush = 0.f;
  return s;
}

void pushStem(GrassStem& s, Vec2 target, float dt, float mass) {
  Vec2 acc = (target - s.bend) * kSpring - s.vel * kDamp;
  s.vel = s.vel + acc * dt;
  s.bend = s.bend + s.vel * dt;
  float maxLen = 7.f / (mass > 0.01f ? 1.f : 1.f);
  float l = core::len(s.bend);
  if (l > maxLen) s.bend = s.bend * (maxLen / l);
}

}  // namespace

void GrassField::init(uint32_t sd, float w, float h, int count) {
  seed = sd ? sd : 1u;
  boundsW = w;
  boundsH = h;
  stems.clear();
  if (count < 0) count = 0;
  stems.reserve(static_cast<std::size_t>(count));
  for (uint32_t i = 0; i < static_cast<uint32_t>(count); ++i)
    stems.push_back(makeStem(i, seed, w, h));
}

Vec2 GrassField::tip(const GrassStem& s) const {
  return Vec2{s.x + s.lean + s.bend.x, s.y - s.h * visualHeight(s) + s.bend.y};
}

float GrassField::visualHeight(const GrassStem& s) const {
  return 1.f - 0.6f * core::clampf(s.crush, 0.f, 1.f);
}

void GrassField::update(float dt, const Wind& wind, float windTime,
                        Vec2 playerPos, const std::vector<CrushSource>& extra) {
  if (dt <= 0.f) return;
  for (auto& s : stems) {
    Vec2 wv = wind.at(Vec2{s.x, s.y}, windTime);
    Vec2 target = wv * (0.055f + 0.012f * s.h);
    float crushWant = 0.f;
    Vec2 away{0.f, 0.f};
    float d = core::dist(Vec2{s.x, s.y}, playerPos);
    if (d < kAgentRadius) {
      Vec2 dir = core::norm(Vec2{s.x, s.y} - playerPos);
      if (core::len(dir) < 0.01f) dir = Vec2{1.f, 0.f};
      away = away + dir * 3.4f;
      crushWant = 0.85f;
    }
    for (const auto& c : extra) {
      if (c.radius <= 0.f) continue;
      float cd = core::dist(Vec2{s.x, s.y}, c.pos);
      if (cd >= c.radius) continue;
      float t = 1.f - cd / c.radius;
      Vec2 dir = core::norm(Vec2{s.x, s.y} - c.pos);
      if (core::len(dir) < 0.01f) dir = Vec2{0.4f, 1.f};
      away = away + dir * (2.2f * t * c.force);
      float cw = 0.7f * t * c.force;
      if (cw > crushWant) crushWant = cw;
    }
    target = target + away;
    s.crush += (crushWant - s.crush) * core::clampf(dt * 9.f, 0.f, 1.f);
    pushStem(s, target, dt, 1.f);
  }
}

}  // namespace phys end
