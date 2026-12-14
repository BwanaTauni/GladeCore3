#pragma once
// crafting.hpp — проверка и атомарный крафт рецепта у станции.
#include <string>
#include <vector>

#include "inventory.hpp"
#include "registry.hpp"

namespace core {

enum class CraftReason { OK, BAD_RECIPE, NEED_STATION, NO_MATERIALS, NO_SPACE };

struct CraftCheck {
  bool ok = false;
  CraftReason reason = CraftReason::OK;
  std::string msg;
  std::vector<CostPart> missing;
};

const char* craftReasonCode(CraftReason r);

CraftCheck canCraft(const Registry& reg, const Inventory& inv,
                    const std::string& recipeId, const std::string& station);
Status craftItem(const Registry& reg, Inventory& inv, const std::string& recipeId,
                 const std::string& station);

}  // namespace core // end
