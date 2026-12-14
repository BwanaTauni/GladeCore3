// stats.cpp — сбор модов со всех надетых вещей и расчёт по формулам 3.9.
#include "stats.hpp"

#include <cmath>

namespace core {

namespace {

struct ModSums {
  double dmgFlat = 0.0;
  double dmgPct = 0.0;
  double chopPct = 0.0;
  double speedPct = 0.0;
  double hpFlat = 0.0;
  double armor = 0.0;

  void add(const ItemDef& d) {
    dmgFlat += d.mod("tree_damage");
    dmgPct += d.mod("tree_damage_pct");
    chopPct += d.mod("chop_rate_pct");
    speedPct += d.mod("move_speed_pct");
    hpFlat += d.mod("max_hp");
    armor += d.mod("armor");
  }
};

ModSums sumMods(const Registry& reg, const Equipment& eq) {
  ModSums s;
  for (int i = 0; i < EQ_COUNT; ++i) {
    const std::string& id = eq.slots[i];
    if (id.empty()) continue;
    const ItemDef* d = reg.item(id);
    if (d) s.add(*d);
  }
  return s;
}

}  // namespace

Stats computeStats(const Registry& reg, const Equipment& eq) {
  Stats st;
  ModSums m = sumMods(reg, eq);
  double dmg = std::floor((2.0 + m.dmgFlat) * (1.0 + m.dmgPct / 100.0));
  if (dmg < 1.0) dmg = 1.0;
  st.treeDamage = static_cast<int>(dmg);
  double interval = std::floor(900.0 / (1.0 + m.chopPct / 100.0) + 0.5);
  if (interval < 1.0) interval = 1.0;
  st.chopIntervalMs = static_cast<int>(interval);
  st.moveSpeed = static_cast<float>(95.0 * (1.0 + m.speedPct / 100.0));
  st.maxHp = static_cast<int>(100.0 + m.hpFlat);
  st.armor = static_cast<int>(m.armor);
  return st;
}

}  // namespace core end
