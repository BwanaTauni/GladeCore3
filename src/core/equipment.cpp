// equipment.cpp — надевание из инвентаря, снятие, выбор слота, что в руках.
#include "equipment.hpp"

namespace core {

namespace {

const char* kSlotIds[EQ_COUNT] = {"head",  "chest", "gloves", "feet", "ring1",
                                  "ring2", "amulet", "hand_l", "hand_r"};

}  // namespace

const char* equipSlotId(int es) {
  if (es < 0 || es >= EQ_COUNT) return "?";
  return kSlotIds[es];
}

void Equipment::clear() {
  for (int i = 0; i < EQ_COUNT; ++i) slots[i].clear();
}

int Equipment::slotIndex(const std::string& id) const {
  for (int i = 0; i < EQ_COUNT; ++i)
    if (id == kSlotIds[i]) return i;
  return -1;
}

bool Equipment::canEquip(const Registry& reg, const std::string& itemId,
                         int es) const {
  if (es < 0 || es >= EQ_COUNT) return false;
  const ItemDef* def = reg.item(itemId);
  if (!def) return false;
  for (const auto& s : def->slots)
    if (s == kSlotIds[es]) return true;
  return false;
}

int Equipment::autoSlot(const Registry& reg, const std::string& itemId) const {
  const ItemDef* def = reg.item(itemId);
  if (!def) return -1;
  for (const auto& s : def->slots) {
    int idx = slotIndex(s);
    if (idx < 0) continue;
    if (slots[idx].empty()) return idx;
  }
  for (const auto& s : def->slots) {
    int idx = slotIndex(s);
    if (idx >= 0) return idx;
  }
  return -1;
}

Status Equipment::equipFrom(const Registry& reg, Inventory& inv, int invIndex,
                            int es) {
  if (invIndex < 0 || invIndex >= inv.size())
    return Status::err("BAD_SLOT", "нет такой ячейки инвентаря");
  if (es < 0 || es >= EQ_COUNT)
    return Status::err("BAD_SLOT", "нет такого слота экипировки");
  Slot& src = inv.slots[static_cast<std::size_t>(invIndex)];
  if (src.empty()) return Status::err("BAD_ITEM", "ячейка пуста");
  if (!canEquip(reg, src.id, es))
    return Status::err("BAD_SLOT", "предмет " + src.id + " не встаёт в слот " +
                                       equipSlotId(es));
  std::string prev = slots[es];
  slots[es] = src.id;
  if (!prev.empty()) {
    src.id = prev;
    src.count = 1;
  } else {
    src = Slot{};
  }
  return Status::Ok();
}

Status Equipment::unequip(const Registry& reg, Inventory& inv, int es) {
  (void)reg;
  if (es < 0 || es >= EQ_COUNT)
    return Status::err("BAD_SLOT", "нет такого слота экипировки");
  if (slots[es].empty()) return Status::err("BAD_ITEM", "слот уже пуст");
  int freeIdx = inv.firstFree();
  if (freeIdx < 0) return Status::err("NO_SPACE", "рюкзак полон");
  inv.slots[static_cast<std::size_t>(freeIdx)] = Slot{slots[es], 1};
  slots[es].clear();
  return Status::Ok();
}

std::string Equipment::toolInHands() const {
  if (!slots[EQ_HAND_R].empty()) return slots[EQ_HAND_R];
  if (!slots[EQ_HAND_L].empty()) return slots[EQ_HAND_L];
  return "bare_hands";
}

}  // namespace core end
