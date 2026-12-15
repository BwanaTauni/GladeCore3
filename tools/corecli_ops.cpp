// corecli_ops.cpp — операции инвентаря/экипировки и разбор запросов протокола.
#include "corecli_ops.hpp"

namespace cli {

namespace {

int findInvItem(const core::Inventory& inv, const std::string& id) {
  for (int i = 0; i < inv.size(); ++i) {
    const core::Slot& sl = inv.slots[static_cast<std::size_t>(i)];
    if (!sl.empty() && sl.id == id) return i;
  }
  return -1;
}

core::Status opEquip(core::GameSession& s, const JVal& req) {
  std::string slotId = argStr(req, "slot", "");
  std::string itemId = argStr(req, "item", "");
  if (itemId.empty())
    return core::Status::err("BAD_ITEM", "не указан предмет");
  int es = -1;
  int srcIdx = findInvItem(s.inv, itemId);
  if (slotId.empty() || slotId == "auto") {
    if (srcIdx < 0)
      return core::Status::err("BAD_ITEM", "предмета нет в инвентаре: " + itemId);
    es = s.equip.autoSlot(s.reg, itemId);
    if (es < 0)
      return core::Status::err("BAD_SLOT", "предмет нельзя надеть: " + itemId);
  } else {
    es = s.equip.slotIndex(slotId);
    if (es < 0) return core::Status::err("BAD_SLOT", "нет слота " + slotId);
    if (!s.equip.canEquip(s.reg, itemId, es))
      return core::Status::err("BAD_SLOT",
                               "предмет " + itemId + " не встаёт в слот " + slotId);
    if (srcIdx < 0 && s.equip.slots[es] == itemId) return core::Status::Ok();
    if (srcIdx < 0)
      return core::Status::err("BAD_ITEM", "предмета нет в инвентаре: " + itemId);
  }
  return s.equipAt(srcIdx, es);
}

core::Status opUnequip(core::GameSession& s, const JVal& req) {
  std::string slotId = argStr(req, "slot", "");
  int es = s.equip.slotIndex(slotId);
  if (es < 0) return core::Status::err("BAD_SLOT", "нет слота " + slotId);
  return s.unequipSlot(es);
}

}  // namespace

JVal opInventory(core::GameSession& s, const std::string& op, const JVal& req,
                 core::Status& st, bool& handled) {
  handled = true;
  if (op == "add") {
    std::string id = argStr(req, "id", "");
    int n = static_cast<int>(argNum(req, "count", 1.0));
    if (!s.reg.item(id)) {
      st = core::Status::err("BAD_ITEM", "нет предмета " + id);
      return JVal::null();
    }
    if (n < 0) {
      st = core::Status::err("PARSE_ERROR", "отрицательное количество");
      return JVal::null();
    }
    int left = s.inv.add(s.reg, id, n);
    JVal o = JVal::object();
    o.set("added", JVal::integer(n - left));
    o.set("left", JVal::integer(left));
    o.set("count", JVal::integer(s.inv.count(id)));
    return o;
  }
  if (op == "remove") {
    std::string id = argStr(req, "id", "");
    int n = static_cast<int>(argNum(req, "count", 1.0));
    if (!s.reg.item(id)) {
      st = core::Status::err("BAD_ITEM", "нет предмета " + id);
      return JVal::null();
    }
    if (n < 0) n = 0;
    if (!s.inv.remove(s.reg, id, n)) {
      st = core::Status::err("NO_MATERIALS",
                             "не хватает " + id + " для снятия " +
                                 std::to_string(n));
      return JVal::null();
    }
    JVal o = JVal::object();
    o.set("count", JVal::integer(s.inv.count(id)));
    return o;
  }
  if (op == "count") {
    JVal o = JVal::object();
    o.set("count", JVal::integer(s.inv.count(argStr(req, "id", ""))));
    return o;
  }
  if (op == "move" || op == "swap") {
    int from = static_cast<int>(argNum(req, "from", -1));
    int to = static_cast<int>(argNum(req, "to", -1));
    bool ok = op == "swap" ? s.inv.swapSlots(from, to)
                           : s.inv.moveSlot(s.reg, from, to);
    if (!ok) {
      st = core::Status::err("BAD_SLOT", "нельзя перенести " +
                                             std::to_string(from) + " -> " +
                                             std::to_string(to));
      return JVal::null();
    }
    return invJson(s.inv);
  }
  if (op == "equip") {
    st = opEquip(s, req);
    if (!st.ok) return JVal::null();
    JVal o = JVal::object();
    o.set("equipment", equipJson(s.equip));
    o.set("stats", statsJson(s));
    return o;
  }
  if (op == "unequip") {
    st = opUnequip(s, req);
    if (!st.ok) return JVal::null();
    JVal o = JVal::object();
    o.set("equipment", equipJson(s.equip));
    o.set("stats", statsJson(s));
    return o;
  }
  if (op == "stats") return statsJson(s);
  handled = false;
  return JVal::null();
}

}  // namespace cli end
