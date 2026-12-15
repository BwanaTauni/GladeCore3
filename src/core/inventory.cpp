// inventory.cpp — операции инвентаря: стопки, переполнение, перенос, обмен.
#include "inventory.hpp"

#include <algorithm>

namespace core {

void Inventory::init(int n) {
  slots.assign(static_cast<std::size_t>(n < 1 ? 1 : n), Slot{});
  selected = 0;
}

void Inventory::clear() {
  for (auto& s : slots) {
    s.id.clear();
    s.count = 0;
  }
  selected = 0;
}

int Inventory::count(const std::string& id) const {
  int total = 0;
  for (const auto& s : slots)
    if (s.id == id) total += s.count;
  return total;
}

int Inventory::firstFree() const {
  for (int i = 0; i < size(); ++i)
    if (slots[static_cast<std::size_t>(i)].empty()) return i;
  return -1;
}

int Inventory::firstAccept(const Registry& reg, const std::string& id) const {
  const ItemDef* def = reg.item(id);
  int maxStack = def ? def->maxStack : 1;
  for (int i = 0; i < size(); ++i) {
    const Slot& s = slots[static_cast<std::size_t>(i)];
    if (s.empty()) return i;
    if (s.id == id && s.count < maxStack) return i;
  }
  return -1;
}

int Inventory::add(const Registry& reg, const std::string& id, int n) {
  if (n <= 0) return 0;
  const ItemDef* def = reg.item(id);
  int maxStack = def ? def->maxStack : 1;
  if (maxStack < 1) maxStack = 1;
  int left = n;
  for (auto& s : slots) {
    if (left <= 0) break;
    if (s.empty() || s.id != id) continue;
    int room = maxStack - s.count;
    if (room <= 0) continue;
    int put = std::min(room, left);
    s.count += put;
    left -= put;
  }
  for (auto& s : slots) {
    if (left <= 0) break;
    if (!s.empty()) continue;
    int put = std::min(maxStack, left);
    s.id = id;
    s.count = put;
    left -= put;
  }
  return left;
}

bool Inventory::remove(const Registry& reg, const std::string& id, int n) {
  (void)reg;
  if (n <= 0) return true;
  if (count(id) < n) return false;
  int left = n;
  for (int i = size() - 1; i >= 0 && left > 0; --i) {
    Slot& s = slots[static_cast<std::size_t>(i)];
    if (s.empty() || s.id != id) continue;
    int take = std::min(s.count, left);
    s.count -= take;
    left -= take;
    if (s.count <= 0) {
      s.count = 0;
      s.id.clear();
    }
  }
  return left == 0;
}

bool Inventory::moveSlot(const Registry& reg, int a, int b) {
  if (a < 0 || b < 0 || a >= size() || b >= size() || a == b) return false;
  Slot& sa = slots[static_cast<std::size_t>(a)];
  Slot& sb = slots[static_cast<std::size_t>(b)];
  if (sa.empty()) return false;
  const ItemDef* def = reg.item(sa.id);
  int maxStack = def ? def->maxStack : 1;
  if (maxStack < 1) maxStack = 1;
  if (sb.empty()) {
    sb = sa;
    sa = Slot{};
    return true;
  }
  if (sb.id != sa.id) return false;
  int room = maxStack - sb.count;
  if (room <= 0) return false;
  int put = std::min(room, sa.count);
  sb.count += put;
  sa.count -= put;
  if (sa.count <= 0) sa = Slot{};
  return true;
}

bool Inventory::swapSlots(int a, int b) {
  if (a < 0 || b < 0 || a >= size() || b >= size() || a == b) return false;
  std::swap(slots[static_cast<std::size_t>(a)], slots[static_cast<std::size_t>(b)]);
  return true;
}

}  // namespace core end
