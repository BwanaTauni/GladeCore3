// save.cpp — запись сохранения v1: часы, ГПСЧ, игрок, инвентарь, экипировка, сущности.
#include "save.hpp"

#include <cmath>
#include <fstream>

#include "json.hpp"

namespace core {

namespace {

JVal saveInv(const Inventory& inv) {
  JVal o = JVal::object();
  o.set("selected", JVal::integer(inv.selected));
  JVal arr = JVal::array();
  for (const auto& s : inv.slots) {
    if (s.empty()) {
      arr.push(JVal::null());
      continue;
    }
    JVal so = JVal::object();
    so.set("id", JVal::string(s.id));
    so.set("count", JVal::integer(s.count));
    arr.push(std::move(so));
  }
  o.set("slots", std::move(arr));
  return o;
}

JVal saveEquip(const Equipment& eq) {
  JVal o = JVal::object();
  for (int i = 0; i < EQ_COUNT; ++i) {
    const std::string& id = eq.slots[i];
    o.set(equipSlotId(i), id.empty() ? JVal::null() : JVal::string(id));
  }
  return o;
}

JVal saveDrop(const Entity& e) {
  JVal o = JVal::object();
  o.set("id", JVal::integer(e.id));
  o.set("type", JVal::string(objTypeName(e.type)));
  o.set("item", JVal::string(e.item));
  o.set("x", JVal::number(e.pos.x));
  o.set("y", JVal::number(e.pos.y));
  o.set("lock", JVal::number(e.lock));
  o.set("vx", JVal::number(e.vel.x));
  o.set("vy", JVal::number(e.vel.y));
  return o;
}

JVal saveEnt(const Entity& e) {
  if (e.type == ObjType::DROP) return saveDrop(e);
  JVal o = JVal::object();
  o.set("id", JVal::integer(e.id));
  o.set("type", JVal::string(objTypeName(e.type)));
  o.set("x", JVal::number(e.pos.x));
  o.set("y", JVal::number(e.pos.y));
  o.set("hp", JVal::integer(static_cast<long long>(std::lround(e.hp))));
  o.set("state", JVal::string(entStateName(e.state)));
  o.set("rot", JVal::number(e.rot));
  o.set("fall_t", JVal::number(e.fallT));
  return o;
}

bool writeText(const std::string& path, const std::string& text,
               std::string& err) {
  std::ofstream out(path, std::ios::binary);
  if (!out) {
    err = "не открывается на запись " + path;
    return false;
  }
  out << text;
  return static_cast<bool>(out);
}

}  // namespace

Status saveSession(const GameSession& s, const std::string& path) {
  JVal root = JVal::object();
  root.set("version", JVal::integer(kSaveVersion));
  root.set("seed", JVal::uinteger(s.seed));
  root.set("clock_s", JVal::number(s.clock));
  root.set("day", JVal::integer(s.day));
  root.set("tick", JVal::integer(s.tickNo));
  root.set("rng", JVal::uinteger(s.rng.s));
  JVal pl = JVal::object();
  pl.set("x", JVal::number(s.player.pos.x));
  pl.set("y", JVal::number(s.player.pos.y));
  pl.set("fx", JVal::number(s.player.facing.x));
  pl.set("fy", JVal::number(s.player.facing.y));
  root.set("player", std::move(pl));
  root.set("inventory", saveInv(s.inv));
  root.set("equipment", saveEquip(s.equip));
  JVal ents = JVal::array();
  for (const auto& e : s.world.entities) ents.push(saveEnt(e));
  root.set("entities", std::move(ents));
  root.set("next_id", JVal::integer(s.world.nextId));
  std::string err;
  if (!writeText(path, writeJson(root) + "\n", err))
    return Status::err("IO_ERROR", err);
  return Status::Ok();
}

Status GameSession::save(const std::string& path) {
  return saveSession(*this, path);
}

Status GameSession::load(const std::string& path) {
  return loadSession(*this, path);
}

}  // namespace core end
