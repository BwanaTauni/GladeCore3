#pragma once
// stats.hpp — итоговые характеристики персонажа по формулам 3.9.
#include "equipment.hpp"
#include "registry.hpp"

namespace core {

struct Stats {
  int treeDamage = 2;
  int chopIntervalMs = 900;
  float moveSpeed = 95.f;
  int maxHp = 100;
  int armor = 0;
};

Stats computeStats(const Registry& reg, const Equipment& eq);

}  // namespace core // end
