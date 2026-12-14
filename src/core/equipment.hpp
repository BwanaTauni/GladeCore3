#pragma once
// equipment.hpp — 9 слотов куклы и операции надевания/снятия с обменом.
#include <string>

#include "inventory.hpp"
#include "registry.hpp"

namespace core {

enum EquipSlot {
  EQ_HEAD = 0,
  EQ_CHEST,
  EQ_GLOVES,
  EQ_FEET,
  EQ_RING1,
  EQ_RING2,
  EQ_AMULET,
  EQ_HAND_L,
  EQ_HAND_R,
  EQ_COUNT
};

const char* equipSlotId(int es);

struct Equipment {
  std::string slots[EQ_COUNT];

  void clear();
  int slotIndex(const std::string& id) const;
  bool canEquip(const Registry& reg, const std::string& itemId, int es) const;
  int autoSlot(const Registry& reg, const std::string& itemId) const;
  Status equipFrom(const Registry& reg, Inventory& inv, int invIndex, int es);
  Status unequip(const Registry& reg, Inventory& inv, int es);
  std::string toolInHands() const;
};

}  // namespace core // end
