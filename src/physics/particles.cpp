// particles.cpp — движение частиц: гравитация, парусность, ветер, приземление.
#include "particles.hpp"

#include <cmath>

namespace phys {

using core::Vec2;

namespace {

void stepLeaf(Particle& p, const Wind& w, float dt) {
  Vec2 wv = w.at(p.pos, p.size * 0.1f);
  Vec2 acc{wv.x * 0.35f, 40.f};
  p.vel = p.vel + acc * dt;
  p.vel = p.vel * std::exp(-0.6f * dt);
  p.spin += dt * (2.2f + p.size * 0.4f);
  p.pos = p.pos + p.vel * dt + Vec2{std::sin(p.spin) * 6.f * dt, 0.f};
}

void stepChip(Particle& p, float dt) {
  p.vel = p.vel + Vec2{0.f, 300.f} * dt;
  p.vel = p.vel * std::exp(-0.8f * dt);
  p.pos = p.pos + p.vel * dt;
  p.spin += dt * 9.f;
  if (p.pos.y >= p.groundY) {
    p.pos.y = p.groundY;
    p.vel.y = -p.vel.y * 0.35f;
    p.vel.x *= 0.6f;
    if (std::fabs(p.vel.y) < 12.f) p.landed = true;
  }
}

void stepDust(Particle& p, const Wind& w, float dt) {
  Vec2 wv = w.at(p.pos, 0.f);
  p.vel = p.vel + Vec2{wv.x * 0.08f, -18.f} * dt;
  p.vel = p.vel * std::exp(-2.2f * dt);
  p.pos = p.pos + p.vel * dt;
}

void stepSpark(Particle& p, float dt) {
  p.vel = p.vel * std::exp(-6.f * dt);
  p.pos = p.pos + p.vel * dt;
}

void stepFirefly(Particle& p, float dt, float t) {
  Vec2 wander{std::sin(t * 0.7f + p.spin) * 9.f, std::cos(t * 0.5f + p.tone) * 7.f};
  p.vel = p.vel + wander * dt;
  p.vel = p.vel * std::exp(-1.1f * dt);
  p.pos = p.pos + p.vel * dt;
}

bool stepLeafLand(Particle& p, float dt, const Wind& w) {
  if (p.landed) {
    p.fade += dt;
    if (p.fade > 0.8f) p.life = 0.f;
    return false;
  }
  stepLeaf(p, w, dt);
  if (p.pos.y >= p.groundY) {
    p.pos.y = p.groundY;
    p.vel = Vec2{0.f, 0.f};
    p.landed = true;
  }
  return true;
}

}  // namespace

Particle& ParticleSystem::emit(PType t, Vec2 pos, Vec2 vel, float life,
                               float size, uint8_t tone, float groundY) {
  if (static_cast<int>(items.size()) >= kMax) items.erase(items.begin());
  Particle p;
  p.type = t;
  p.pos = pos;
  p.vel = vel;
  p.life = life;
  p.maxLife = life > 0.f ? life : 1.f;
  p.size = size;
  p.tone = tone;
  p.spin = static_cast<float>(items.size() % 17u) * 0.37f;
  p.groundY = groundY > 0.f ? groundY : pos.y + 14.f;
  items.push_back(p);
  return items.back();
}

int ParticleSystem::countOf(PType t) const {
  int n = 0;
  for (const auto& p : items)
    if (p.type == t) ++n;
  return n;
}

void ParticleSystem::update(float dt, const Wind& wind) {
  if (dt <= 0.f) return;
  time += dt;
  for (std::size_t i = 0; i < items.size();) {
    Particle& p = items[i];
    p.life -= dt;
    if (p.life <= 0.f) {
      items.erase(items.begin() + static_cast<long>(i));
      continue;
    }
    switch (p.type) {
      case PType::LEAF: stepLeafLand(p, dt, wind); break;
      case PType::CHIP:
        if (!p.landed) stepChip(p, dt);
        break;
      case PType::DUST: stepDust(p, wind, dt); break;
      case PType::SPARK: stepSpark(p, dt); break;
      case PType::FIREFLY: stepFirefly(p, dt, time); break;
    }
    ++i;
  }
}

}  // namespace phys end
