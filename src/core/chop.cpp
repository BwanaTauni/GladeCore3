// chop.cpp — урон дереву, падение, пенёк, выпадение дропов и магнит.
#include "chop.hpp"

#include <cmath>

namespace core {

int countDrops(const World& w) {
  int n = 0;
  for (const auto& e : w.entities)
    if (e.type == ObjType::DROP) ++n;
  return n;
}

bool spawnDrop(World& w, Vec2 at, const std::string& item, Vec2 vel,
               const DropCtx& c) {
  if (!c.tun) return false;
  if (countDrops(w) >= c.tun->maxEntities) return false;
  Entity e;
  e.type = ObjType::DROP;
  e.state = EntState::IDLE;
  e.pos = at;
  e.radius = 2.f;
  e.item = item;
  e.vel = vel;
  e.lock = c.tun->magnetDelayS;
  int id = w.addEntity(e);
  if (c.ev) c.ev->push(Ev::DROP_SPAWN, at.x, at.y, 0.f, id);
  return true;
}

void spawnDropBurst(World& w, Vec2 at, const std::string& item, int n,
                    const DropCtx& c) {
  for (int i = 0; i < n; ++i) {
    float a = c.rng ? c.rng->rangeF(0.f, 6.2831853f) : 0.f;
    float sp = c.rng ? c.rng->rangeF(28.f, 62.f) : 40.f;
    Vec2 vel{std::cos(a) * sp, std::sin(a) * sp};
    Vec2 p{at.x + std::cos(a) * 3.f, at.y + std::sin(a) * 3.f};
    spawnDrop(w, p, item, vel, c);
  }
}

void applyChopHit(World& w, int targetId, int damage, Vec2 fromPos,
                  const DropCtx& c) {
  Entity* e = w.byId(targetId);
  if (!e) return;
  bool tree = e->type == ObjType::TREE && e->state == EntState::STANDING;
  bool stump = e->type == ObjType::STUMP;
  if (!tree && !stump) return;
  if (c.ev) c.ev->push(Ev::CHOP_HIT, e->pos.x, e->pos.y, static_cast<float>(damage),
                       e->id);
  e->hp -= static_cast<float>(damage);
  if (e->hp > 0.f) return;
  if (tree) {
    e->state = EntState::FALLING;
    e->fallT = 0.f;
    e->rot = 0.f;
    if (c.ev) c.ev->push(Ev::TREE_FALL_START, e->pos.x, e->pos.y, 0.f, e->id);
    return;
  }
  // Пенёк срублен до конца: пара брёвен и удаление.
  const ObjDef* def = c.reg ? c.reg->object("stump") : nullptr;
  int mn = def ? def->dropMin : 0;
  int mx = def ? def->dropMax : 0;
  std::string item = def ? def->dropItem : std::string();
  int n = mn + (c.rng && mx > mn ? static_cast<int>(c.rng->next() %
                                                   static_cast<unsigned>(mx - mn + 1))
                                 : 0);
  Vec2 at = e->pos;
  int id = e->id;
  if (c.ev) c.ev->push(Ev::STUMP_REMOVED, at.x, at.y, 0.f, id);
  w.removeEntity(id);
  if (!item.empty() && n > 0) spawnDropBurst(w, at, item, n, c);
  (void)fromPos;
}

void tickFalling(World& w, float dt, const DropCtx& c) {
  const ObjDef* treeDef = c.reg ? c.reg->object("tree") : nullptr;
  const ObjDef* stumpDef = c.reg ? c.reg->object("stump") : nullptr;
  float fallS = treeDef && treeDef->fallMs > 0 ? treeDef->fallMs / 1000.f : 0.7f;
  for (auto& e : w.entities) {
    if (e.type != ObjType::TREE || e.state != EntState::FALLING) continue;
    e.fallT += dt;
    float p = clampf(e.fallT / fallS, 0.f, 1.f);
    e.rot = 88.f * p * p;
    if (p < 1.f) continue;
    e.state = EntState::STUMP;
    e.rot = 0.f;
    e.hp = stumpDef ? static_cast<float>(stumpDef->hp) : 10.f;
    e.radius = stumpDef ? stumpDef->radius : 5.f;
    if (c.ev) c.ev->push(Ev::TREE_LAND, e.pos.x, e.pos.y, 0.f, e.id);
    if (treeDef && !treeDef->dropItem.empty()) {
      int mn = treeDef->dropMin;
      int mx = treeDef->dropMax;
      int n = mn + (c.rng && mx > mn
                        ? static_cast<int>(c.rng->next() %
                                           static_cast<unsigned>(mx - mn + 1))
                        : 0);
      spawnDropBurst(w, e.pos, treeDef->dropItem, n, c);
    }
  }
}

namespace {

void stepDrift(Entity& d, float dt) {
  d.pos = d.pos + d.vel * dt;
  float f = std::exp(-4.5f * dt);
  d.vel = d.vel * f;
}

bool stepMagnet(Entity& d, const Player& pl, float dt, const Tuning& t) {
  Vec2 to = pl.pos - d.pos;
  float dl = len(to);
  if (dl > t.magnetRadius) return false;
  Vec2 dir = dl > 1e-4f ? to * (1.f / dl) : Vec2{0.f, 0.f};
  float sp = len(d.vel);
  sp = std::min(t.magnetSpeed, sp + t.magnetSpeed * 4.f * dt);
  d.vel = dir * sp;
  d.pos = d.pos + d.vel * dt;
  return true;
}

void pickupOrDeny(World& w, Entity& d, Inventory& inv, const DropCtx& c) {
  if (!c.reg) return;
  int left = inv.add(*c.reg, d.item, 1);
  if (left == 0) {
    if (c.ev) c.ev->push(Ev::PICKUP, d.pos.x, d.pos.y, 0.f, d.id);
    w.removeEntity(d.id);
  } else {
    d.lock = 0.5f;
    if (c.ev) c.ev->push(Ev::DENY, d.pos.x, d.pos.y, 0.f, d.id);
  }
}

}  // namespace

void tickDrops(World& w, Player& pl, Inventory& inv, float dt,
               const DropCtx& c) {
  if (!c.tun) return;
  const Tuning& t = *c.tun;
  for (std::size_t i = 0; i < w.entities.size();) {
    Entity& d = w.entities[i];
    if (d.type != ObjType::DROP) {
      ++i;
      continue;
    }
    int id = d.id;
    if (d.lock > 0.f) {
      d.lock -= dt;
      stepDrift(d, dt);
      ++i;
      continue;
    }
    if (!stepMagnet(d, pl, dt, t)) {
      ++i;
      continue;
    }
    if (dist(d.pos, pl.pos) < t.pickupRadius) {
      pickupOrDeny(w, d, inv, c);
      if (!w.byId(id)) continue;
    }
    ++i;
  }
}

}  // namespace core end
