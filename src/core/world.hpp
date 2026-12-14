#pragma once
// world.hpp — сущности поляны: деревья, пеньки, верстаки, дропы; поиск и коллизии.
#include <string>
#include <vector>

#include "events.hpp"
#include "math2d.hpp"
#include "registry.hpp"
#include "status.hpp"

namespace core {

enum class ObjType { TREE, STUMP, WORKBENCH, DROP };
enum class EntState { STANDING, FALLING, STUMP, IDLE };

const char* objTypeName(ObjType t);
const char* entStateName(EntState s);
ObjType objTypeFromName(const std::string& s);
EntState entStateFromName(const std::string& s);

struct Entity {
  int id = 0;
  ObjType type = ObjType::TREE;
  EntState state = EntState::STANDING;
  Vec2 pos;
  float radius = 0.f;
  float hp = 0.f;
  float rot = 0.f;
  float fallT = 0.f;
  std::string item;
  float lock = 0.f;
  Vec2 vel;
};

struct World {
  std::vector<Entity> entities;
  int nextId = 1;
  float boundsW = 1400.f;
  float boundsH = 900.f;
  float margin = 24.f;

  void clear();
  Entity* byId(int id);
  const Entity* byId(int id) const;
  int addEntity(const Entity& e);
  void removeEntity(int id);
  bool isSolid(const Entity& e) const;
  int findChopTarget(Vec2 pos, Vec2 facing, float reach) const;
  bool circleHitsSolid(Vec2 p, float r) const;
  bool rectBlocked(Vec2 corner, float side, Vec2 playerPos, float playerR) const;
  bool insideBounds(Vec2 corner, float side) const;
  void solidsAround(Vec2 p, float r, std::vector<const Entity*>& out) const;
};

}  // namespace core // end
