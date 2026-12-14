// corecli_ops2.cpp — сборка ответов, тики, крафт, установка, сохранение, диспетчер.
#include <fstream>

#include "../src/core/save.hpp"
#include "corecli_ops.hpp"

namespace cli {

using core::JVal;

namespace {

JVal entJson(const core::Entity& e) {
  JVal o = JVal::object();
  o.set("id", JVal::integer(e.id));
  o.set("type", JVal::string(core::objTypeName(e.type)));
  o.set("x", JVal::number(e.pos.x));
  o.set("y", JVal::number(e.pos.y));
  if (e.type == core::ObjType::DROP) {
    o.set("item", JVal::string(e.item));
    o.set("lock", JVal::number(e.lock));
    return o;
  }
  o.set("hp", JVal::number(e.hp));
  o.set("state", JVal::string(core::entStateName(e.state)));
  o.set("rot", JVal::number(e.rot));
  o.set("fall_t", JVal::number(e.fallT));
  return o;
}

}  // namespace

JVal eventsJson(const core::EventQueue& q) {
  JVal arr = JVal::array();
  for (int i = 0; i < q.count; ++i) {
    const core::EvRec& r = q.at(i);
    JVal o = JVal::object();
    o.set("type", JVal::string(core::evName(r.type)));
    o.set("x", JVal::number(r.x));
    o.set("y", JVal::number(r.y));
    o.set("a", JVal::number(r.a));
    o.set("id", JVal::integer(r.id));
    arr.push(std::move(o));
  }
  return arr;
}

JVal invJson(const core::Inventory& inv) {
  JVal o = JVal::object();
  o.set("selected", JVal::integer(inv.selected));
  JVal arr = JVal::array();
  for (const auto& sl : inv.slots) {
    if (sl.empty()) {
      arr.push(JVal::null());
      continue;
    }
    JVal so = JVal::object();
    so.set("id", JVal::string(sl.id));
    so.set("count", JVal::integer(sl.count));
    arr.push(std::move(so));
  }
  o.set("slots", std::move(arr));
  return o;
}

JVal equipJson(const core::Equipment& eq) {
  JVal o = JVal::object();
  for (int i = 0; i < core::EQ_COUNT; ++i) {
    const std::string& id = eq.slots[i];
    o.set(core::equipSlotId(i), id.empty() ? JVal::null() : JVal::string(id));
  }
  return o;
}

JVal statsJson(const core::GameSession& s) {
  core::Stats st = s.stats();
  JVal o = JVal::object();
  o.set("tree_damage", JVal::integer(st.treeDamage));
  o.set("chop_interval_ms", JVal::integer(st.chopIntervalMs));
  o.set("move_speed", JVal::number(st.moveSpeed));
  o.set("max_hp", JVal::integer(st.maxHp));
  o.set("armor", JVal::integer(st.armor));
  o.set("tool", JVal::string(s.equip.toolInHands()));
  return o;
}

JVal dumpState(const core::GameSession& s) {
  JVal o = JVal::object();
  o.set("seed", JVal::uinteger(s.seed));
  o.set("clock_s", JVal::number(s.clock));
  o.set("day", JVal::integer(s.day));
  o.set("tick", JVal::integer(s.tickNo));
  o.set("rng", JVal::uinteger(s.rng.s));
  o.set("hour", JVal::number(s.hourOfDay()));
  o.set("player", numArr(s.player.pos.x, s.player.pos.y));
  o.set("facing", numArr(s.player.facing.x, s.player.facing.y));
  o.set("inventory", invJson(s.inv));
  o.set("equipment", equipJson(s.equip));
  o.set("stats", statsJson(s));
  JVal ents = JVal::array();
  for (const auto& e : s.world.entities) ents.push(entJson(e));
  o.set("entities", std::move(ents));
  o.set("next_id", JVal::integer(s.world.nextId));
  o.set("drops", JVal::integer(s.activeDropCount()));
  return o;
}

JVal opNew(core::GameSession& s, const JVal& req) {
  s.newGame(static_cast<unsigned int>(argNum(req, "seed", 20261215.0)));
  return dumpState(s);
}

JVal opSetPos(core::GameSession& s, const JVal& req) {
  float x = static_cast<float>(argNum(req, "x", s.player.pos.x));
  float y = static_cast<float>(argNum(req, "y", s.player.pos.y));
  float r = s.player.radius;
  s.player.pos = core::clampBox(core::Vec2{x, y}, s.world.margin + r,
                                s.world.margin + r,
                                s.world.boundsW - s.world.margin - r,
                                s.world.boundsH - s.world.margin - r);
  if (!core::finite2(s.player.pos))
    s.player.pos = core::Vec2{s.world.boundsW * 0.5f, s.world.boundsH * 0.5f};
  const JVal* fx = req.find("fx");
  const JVal* fy = req.find("fy");
  if (fx && fy) {
    core::Vec2 f{static_cast<float>(fx->num), static_cast<float>(fy->num)};
    if (core::len(f) > 1e-4f) s.player.facing = core::norm(f);
  }
  JVal o = JVal::object();
  o.set("player", numArr(s.player.pos.x, s.player.pos.y));
  return o;
}

}  // namespace cli end
