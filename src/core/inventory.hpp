#pragma once
// inventory.hpp — рюкзак и хотбар: 33 ячейки со стопками, перенос и обмен.
#include <string>
#include <vector>

#include "registry.hpp"

namespace core {

struct Slot {
  std::string id;
  int count = 0;
  bool empty() const { return id.empty() || count <= 0; }
};

struct Inventory {
  std::vector<Slot> slots;
  int selected = 0;

  void init(int n);
  int size() const { return static_cast<int>(slots.size()); }
  int add(const Registry& reg, const std::string& id, int n);
  bool remove(const Registry& reg, const std::string& id, int n);
  int count(const std::string& id) const;
  bool moveSlot(const Registry& reg, int a, int b);
  bool swapSlots(int a, int b);
  int firstFree() const;
  int firstAccept(const Registry& reg, const std::string& id) const;
  void clear();
};

}  // namespace core // end
