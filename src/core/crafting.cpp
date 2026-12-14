// crafting.cpp — атомарный крафт: сначала место под результат, потом списание.
#include "crafting.hpp"

namespace core {

const char* craftReasonCode(CraftReason r) {
  switch (r) {
    case CraftReason::OK: return "OK";
    case CraftReason::BAD_RECIPE: return "BAD_RECIPE";
    case CraftReason::NEED_STATION: return "NEED_STATION";
    case CraftReason::NO_MATERIALS: return "NO_MATERIALS";
    case CraftReason::NO_SPACE: return "NO_SPACE";
  }
  return "?";
}

namespace {

std::vector<CostPart> missingParts(const Inventory& inv, const RecipeDef& r) {
  std::vector<CostPart> out;
  for (const auto& n : r.needs) {
    int have = inv.count(n.id);
    if (have < n.count) out.push_back(CostPart{n.id, n.count - have});
  }
  return out;
}

int freeCapacity(const Registry& reg, const Inventory& inv,
                 const std::string& outId) {
  const ItemDef* def = reg.item(outId);
  int maxStack = def ? def->maxStack : 1;
  if (maxStack < 1) maxStack = 1;
  int room = 0;
  for (const auto& s : inv.slots) {
    if (s.empty()) room += maxStack;
    else if (s.id == outId) room += maxStack - s.count;
  }
  return room;
}

}  // namespace

CraftCheck canCraft(const Registry& reg, const Inventory& inv,
                    const std::string& recipeId, const std::string& station) {
  CraftCheck c;
  const RecipeDef* r = reg.recipe(recipeId);
  if (!r) {
    c.reason = CraftReason::BAD_RECIPE;
    c.msg = "нет рецепта " + recipeId;
    return c;
  }
  if (!r->station.empty() && r->station != station) {
    c.reason = CraftReason::NEED_STATION;
    c.msg = "нужна станция " + r->station;
    return c;
  }
  c.missing = missingParts(inv, *r);
  if (!c.missing.empty()) {
    c.reason = CraftReason::NO_MATERIALS;
    c.msg = "не хватает:";
    for (const auto& m : c.missing)
      c.msg += " " + m.id + " x" + std::to_string(m.count);
    return c;
  }
  if (freeCapacity(reg, inv, r->outId) < r->outCount) {
    c.reason = CraftReason::NO_SPACE;
    c.msg = "рюкзак полон";
    return c;
  }
  c.ok = true;
  c.reason = CraftReason::OK;
  return c;
}

Status craftItem(const Registry& reg, Inventory& inv, const std::string& recipeId,
                 const std::string& station) {
  CraftCheck c = canCraft(reg, inv, recipeId, station);
  if (!c.ok) return Status::err(craftReasonCode(c.reason), c.msg);
  const RecipeDef* r = reg.recipe(recipeId);
  if (!r) return Status::err("BAD_RECIPE", "нет рецепта " + recipeId);
  for (const auto& n : r->needs) inv.remove(reg, n.id, n.count);
  inv.add(reg, r->outId, r->outCount);
  return Status::Ok();
}

}  // namespace core end
