// registry_validate.cpp — валидация данных: ссылки существуют, числа в разумных пределах.
#include "registry.hpp"

#include <set>

namespace core {

namespace {

Status bad(const std::string& where, const std::string& what) {
  return Status::err("PARSE_ERROR", "данные: " + where + ": " + what);
}

Status checkItems(const Registry& reg) {
  for (const auto& it : reg.items) {
    if (it.id.empty()) return bad("items.json", "предмет без id");
    if (it.name.empty()) return bad("items.json/" + it.id, "нет имени");
    if (it.maxStack <= 0) return bad("items.json/" + it.id, "max_stack <= 0");
    if (it.kind != "fists" && it.kind != "resource" && it.kind != "tool" &&
        it.kind != "equipment")
      return bad("items.json/" + it.id, "неизвестный kind: " + it.kind);
    if (it.kind == "tool" || it.kind == "equipment") {
      if (it.slots.empty())
        return bad("items.json/" + it.id, "нет допустимых слотов");
      for (const auto& s : it.slots) {
        if (reg.slot(s) == nullptr)
          return bad("items.json/" + it.id, "слот не из slots.json: " + s);
        if (it.kind == "tool" && s != "hand_l" && s != "hand_r")
          return bad("items.json/" + it.id, "инструмент только в руки");
      }
    }
  }
  return Status::Ok();
}

Status checkSlots(const Registry& reg) {
  static const char* kNeed[9] = {"head",  "chest", "gloves", "feet", "ring1",
                                 "ring2", "amulet", "hand_l", "hand_r"};
  if (reg.slots.size() != 9) return bad("slots.json", "слотов должно быть 9");
  std::set<std::string> have;
  for (const auto& s : reg.slots) {
    if (s.name.empty()) return bad("slots.json/" + s.id, "нет имени");
    have.insert(s.id);
  }
  for (const char* n : kNeed)
    if (!have.count(n))
      return bad("slots.json", std::string("не хватает слота ") + n);
  return Status::Ok();
}

Status checkRecipes(const Registry& reg) {
  std::set<std::string> ids;
  for (const auto& r : reg.recipes) {
    if (r.id.empty() || !ids.insert(r.id).second)
      return bad("recipes.json", "пустой или повторный id рецепта");
    if (reg.item(r.outId) == nullptr)
      return bad("recipes.json/" + r.id, "результат не из items.json");
    if (r.outCount <= 0) return bad("recipes.json/" + r.id, "out_count <= 0");
    if (r.needs.empty()) return bad("recipes.json/" + r.id, "нет ингредиентов");
    for (const auto& n : r.needs) {
      if (reg.item(n.id) == nullptr)
        return bad("recipes.json/" + r.id, "ингредиент не из items.json: " + n.id);
      if (n.count <= 0) return bad("recipes.json/" + r.id, "count <= 0");
    }
  }
  return Status::Ok();
}

Status checkObjects(const Registry& reg) {
  for (const auto& o : reg.objects) {
    if (o.type.empty()) return bad("world_objects.json", "объект без типа");
    if (o.type == "stump") continue;
    if (o.radius <= 0.f) return bad("world_objects.json/" + o.type, "radius <= 0");
    if (!o.dropItem.empty()) {
      if (reg.item(o.dropItem) == nullptr)
        return bad("world_objects.json/" + o.type, "дроп не из items.json");
      if (o.dropMin <= 0 || o.dropMax < o.dropMin)
        return bad("world_objects.json/" + o.type, "неверный диапазон дропа");
    }
    for (const auto& c : o.buildCost) {
      if (reg.item(c.id) == nullptr)
        return bad("world_objects.json/" + o.type, "build_cost не из items.json");
      if (c.count <= 0) return bad("world_objects.json/" + o.type, "цена <= 0");
    }
  }
  if (reg.object("tree") == nullptr)
    return bad("world_objects.json", "нет объекта tree");
  if (reg.object("workbench") == nullptr)
    return bad("world_objects.json", "нет объекта workbench");
  if (reg.object("stump") == nullptr)
    return bad("world_objects.json", "нет объекта stump");
  if (reg.layout.boundsW <= 0.f || reg.layout.boundsH <= 0.f)
    return bad("world_objects.json", "не заданы границы мира");
  if (reg.layout.trees.empty())
    return bad("world_objects.json", "нет раскладки деревьев");
  return Status::Ok();
}

}  // namespace

Status validateRegistry(const Registry& reg) {
  Status s = checkItems(reg);
  if (!s.ok) return s;
  s = checkSlots(reg);
  if (!s.ok) return s;
  s = checkRecipes(reg);
  if (!s.ok) return s;
  return checkObjects(reg);
}

}  // namespace core
