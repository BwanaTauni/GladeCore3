// world.cpp — базовые операции мира и проверки пересечений для стройки.
#include "world.hpp"

#include <cmath>

namespace core {

const char* objTypeName(ObjType t) {
  switch (t) {
    case ObjType::TREE: return "tree";
    case ObjType::STUMP: return "stump";
    case ObjType::WORKBENCH: return "workbench";
    case ObjType::DROP: return "drop";
  }
  return "?";
}

ObjType objTypeFromName(const std::string& s) {
  if (s == "tree") return ObjType::TREE;
  if (s == "stump") return ObjType::STUMP;
  if (s == "workbench") return ObjType::WORKBENCH;
  if (s == "drop") return ObjType::DROP;
  return ObjType::TREE;
}

const char* entStateName(EntState s) {
  switch (s) {
    case EntState::STANDING: return "standing";
    case EntState::FALLING: return "falling";
    case EntState::STUMP: return "stump";
    case EntState::IDLE: return "idle";
  }
  return "?";
}

EntState entStateFromName(const std::string& s) {
  if (s == "standing") return EntState::STANDING;
  if (s == "falling") return EntState::FALLING;
  if (s == "stump") return EntState::STUMP;
  return EntState::IDLE;
}

void World::clear() {
  entities.clear();
  nextId = 1;
}

Entity* World::byId(int id) {
  for (auto& e : entities)
    if (e.id == id) return &e;
  return nullptr;
}

const Entity* World::byId(int id) const {
  for (const auto& e : entities)
    if (e.id == id) return &e;
  return nullptr;
}

int World::addEntity(const Entity& e) {
  Entity copy = e;
  if (copy.id == 0) copy.id = nextId++;
  entities.push_back(copy);
  return copy.id;
}

void World::removeEntity(int id) {
  for (std::size_t i = 0; i < entities.size(); ++i) {
    if (entities[i].id == id) {
      entities.erase(entities.begin() + static_cast<long>(i));
      return;
    }
  }
}

bool World::isSolid(const Entity& e) const {
  if (e.type == ObjType::DROP) return false;
  if (e.type == ObjType::TREE) return e.state == EntState::STANDING;
  if (e.type == ObjType::STUMP) return true;
  if (e.type == ObjType::WORKBENCH) return true;
  return false;
}

int World::findChopTarget(Vec2 pos, Vec2 facing, float reach) const {
  int best = -1;
  float bestD = reach;
  float bestDot = -2.f;
  for (const auto& e : entities) {
    bool choppable = (e.type == ObjType::TREE && e.state == EntState::STANDING) ||
                     (e.type == ObjType::STUMP);
    if (!choppable) continue;
    float d = dist(pos, e.pos);
    if (d > reach) continue;
    float fd = dot(norm(e.pos - pos), facing);
    if (d < bestD - 1e-4f || (std::fabs(d - bestD) <= 1e-4f && fd > bestDot)) {
      best = e.id;
      bestD = d;
      bestDot = fd;
    }
  }
  return best;
}

bool World::circleHitsSolid(Vec2 p, float r) const {
  for (const auto& e : entities) {
    if (!isSolid(e)) continue;
    if (dist(p, e.pos) < r + e.radius) return true;
  }
  return false;
}

namespace {

bool circleHitsRect(Vec2 c, float cr, Vec2 corner, float side) {
  float nx = clampf(c.x, corner.x, corner.x + side);
  float ny = clampf(c.y, corner.y, corner.y + side);
  return dist(c, Vec2{nx, ny}) < cr;
}

}  // namespace

bool World::insideBounds(Vec2 corner, float side) const {
  if (corner.x < margin || corner.y < margin) return false;
  if (corner.x + side > boundsW - margin) return false;
  if (corner.y + side > boundsH - margin) return false;
  return true;
}

bool World::rectBlocked(Vec2 corner, float side, Vec2 playerPos,
                        float playerR) const {
  for (const auto& e : entities) {
    if (!isSolid(e)) continue;
    if (e.type == ObjType::WORKBENCH) {
      float half = e.radius + 1.f;
      if (corner.x < e.pos.x + half && corner.x + side > e.pos.x - half &&
          corner.y < e.pos.y + half && corner.y + side > e.pos.y - half)
        return true;
      continue;
    }
    if (circleHitsRect(e.pos, e.radius, corner, side)) return true;
  }
  if (circleHitsRect(playerPos, playerR, corner, side)) return true;
  return false;
}

void World::solidsAround(Vec2 p, float r, std::vector<const Entity*>& out) const {
  out.clear();
  for (const auto& e : entities) {
    if (!isSolid(e)) continue;
    if (dist(p, e.pos) < r + e.radius) out.push_back(&e);
  }
}

}  // namespace core end
