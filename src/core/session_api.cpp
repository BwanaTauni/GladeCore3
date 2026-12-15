// session_api.cpp — операции сессии: надеть/снять, крафт у станции, установка.
#include <cmath>

#include "session.hpp"

namespace core {

Status GameSession::equipAt(int invIndex, int slot) {
  int es = slot;
  if (es < 0) {
    if (invIndex < 0 || invIndex >= inv.size())
      return Status::err("BAD_SLOT", "нет такой ячейки инвентаря");
    const Slot& s = inv.slots[static_cast<std::size_t>(invIndex)];
    if (s.empty()) return Status::err("BAD_ITEM", "ячейка пуста");
    es = equip.autoSlot(reg, s.id);
    if (es < 0)
      return Status::err("BAD_SLOT", "предмет " + s.id + " нельзя надеть");
  }
  Status st = equip.equipFrom(reg, inv, invIndex, es);
  if (st.ok) {
    events.push(Ev::EQUIP, player.pos.x, player.pos.y, 0.f, es);
    player.hitFlash = 0.f;
  } else {
    events.push(Ev::DENY, player.pos.x, player.pos.y, 0.f, es);
  }
  return st;
}

Status GameSession::unequipSlot(int slot) {
  Status st = equip.unequip(reg, inv, slot);
  if (!st.ok) events.push(Ev::DENY, player.pos.x, player.pos.y, 0.f, slot);
  return st;
}

Status GameSession::craftRecipe(const std::string& recipeId,
                                const std::string& station) {
  Status st = craftItem(reg, inv, recipeId, station);
  if (st.ok) {
    events.push(Ev::CRAFT_OK, player.pos.x, player.pos.y, 0.f, 0);
  } else {
    events.push(Ev::DENY, player.pos.x, player.pos.y, 0.f, 0);
  }
  return st;
}

namespace {

float snapDown(float v, int snap) {
  float s = static_cast<float>(snap > 0 ? snap : 8);
  return std::floor(v / s) * s;
}

bool payCost(const Registry& reg, Inventory& inv,
             const std::vector<CostPart>& cost) {
  for (const auto& c : cost)
    if (inv.count(c.id) < c.count) return false;
  for (const auto& c : cost) inv.remove(reg, c.id, c.count);
  return true;
}

}  // namespace

Status GameSession::placeAt(const std::string& type, float x, float y) {
  const ObjDef* def = reg.object(type);
  if (!def) return Status::err("BAD_ITEM", "нет объекта " + type);
  float side = static_cast<float>(def->footprint > 0 ? def->footprint : 16);
  Vec2 corner{snapDown(x, tun.snap), snapDown(y, tun.snap)};
  if (!world.insideBounds(corner, side))
    return Status::err("BLOCKED", "за границей мира");
  if (world.rectBlocked(corner, side, player.pos, player.radius))
    return Status::err("BLOCKED", "место занято");
  for (const auto& c : def->buildCost)
    if (inv.count(c.id) < c.count)
      return Status::err("NO_MATERIALS", "не хватает: " + c.id + " x" +
                                            std::to_string(c.count) +
                                            " (есть " +
                                            std::to_string(inv.count(c.id)) + ")");
  payCost(reg, inv, def->buildCost);
  Entity e;
  e.type = objTypeFromName(type);
  e.state = EntState::IDLE;
  e.pos = Vec2{corner.x + side * 0.5f, corner.y + side * 0.5f};
  e.radius = def->radius > 0.f ? def->radius : 7.f;
  e.hp = static_cast<float>(def->hp);
  int id = world.addEntity(e);
  events.push(Ev::PLACE_OK, e.pos.x, e.pos.y, side, id);
  return Status::Ok();
}

}  // namespace core end
