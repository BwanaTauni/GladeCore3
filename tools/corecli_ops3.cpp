// corecli_ops3.cpp — тики, крафт, установка, сохранение и главный диспетчер.
#include "../src/core/save.hpp"
#include "corecli_ops.hpp"

namespace cli {

using core::JVal;

JVal opTick(core::GameSession& s, const JVal& req, bool untilLand, int limit,
            core::Status& st) {
  int n = static_cast<int>(argNum(req, "n", untilLand ? 0.0 : 1.0));
  if (untilLand) n = limit > 0 ? limit : 2000;
  core::Command cmd;
  cmd.mx = static_cast<float>(argNum(req, "mx", 0.0));
  cmd.my = static_cast<float>(argNum(req, "my", 0.0));
  cmd.chopHeld = argBool(req, "chop", false);
  cmd.chopPressed = argBool(req, "chop_pressed", false);
  JVal evs = JVal::array();
  int ticks = 0;
  bool landed = false;
  for (int i = 0; i < n; ++i) {
    core::EventQueue& q = s.tick(cmd);
    ++ticks;
    JVal part = eventsJson(q);
    for (const auto& e : part.arr) evs.push(e);
    if (untilLand) {
      bool hitLand = false;
      for (int k = 0; k < q.count; ++k)
        if (q.at(k).type == core::Ev::TREE_LAND) hitLand = true;
      if (hitLand) {
        landed = true;
        break;
      }
    }
  }
  JVal o = JVal::object();
  o.set("ticks", JVal::integer(ticks));
  o.set("landed", JVal::boolean(landed));
  o.set("events", std::move(evs));
  o.set("tick", JVal::integer(s.tickNo));
  o.set("player", numArr(s.player.pos.x, s.player.pos.y));
  o.set("drops", JVal::integer(s.activeDropCount()));
  st = core::Status::Ok();
  return o;
}

JVal opCraft(core::GameSession& s, const JVal& req, core::Status& st) {
  std::string recipe = argStr(req, "recipe", "");
  std::string station = argStr(req, "station", "");
  st = s.craftRecipe(recipe, station);
  JVal o = JVal::object();
  if (!st.ok) {
    o.set("reason", JVal::string(st.code));
    return o;
  }
  o.set("recipe", JVal::string(recipe));
  o.set("inventory", invJson(s.inv));
  return o;
}

JVal opPlace(core::GameSession& s, const JVal& req, core::Status& st) {
  std::string type = argStr(req, "type", "workbench");
  float x = static_cast<float>(argNum(req, "x", 0.0));
  float y = static_cast<float>(argNum(req, "y", 0.0));
  st = s.placeAt(type, x, y);
  JVal o = JVal::object();
  if (!st.ok) {
    o.set("reason", JVal::string(st.code));
    return o;
  }
  const core::Entity& last = s.world.entities.back();
  o.set("id", JVal::integer(last.id));
  o.set("x", JVal::number(last.pos.x));
  o.set("y", JVal::number(last.pos.y));
  o.set("inventory", invJson(s.inv));
  return o;
}

JVal opSave(core::GameSession& s, const JVal& req, core::Status& st) {
  st = core::saveSession(s, argStr(req, "path", ""));
  JVal o = JVal::object();
  o.set("saved", JVal::boolean(st.ok));
  return o;
}

JVal opLoad(core::GameSession& s, const std::string& dataDir, const JVal& req,
            core::Status& st) {
  std::string path = argStr(req, "path", "");
  bool fixture = argStr(req, "op", "") == "load_fixture";
  st = core::loadSession(s, path);
  if (!st.ok && fixture) st = core::loadSession(s, dataDir + "/" + path);
  return dumpState(s);
}

JVal runOp(core::GameSession& s, const std::string& dataDir, const JVal& req,
           core::Status& st) {
  std::string op = argStr(req, "op", "");
  st = core::Status::Ok();
  if (op == "ping") {
    JVal o = JVal::object();
    o.set("pong", JVal::boolean(true));
    o.set("version", JVal::integer(1));
    return o;
  }
  if (op == "dump") return dumpState(s);
  if (op == "events") return eventsJson(s.events);
  if (op == "new") return opNew(s, req);
  if (op == "set_pos") return opSetPos(s, req);
  if (op == "set_clock") {
    s.clock = static_cast<float>(argNum(req, "s", 0.0));
    JVal o = JVal::object();
    o.set("clock_s", JVal::number(s.clock));
    o.set("hour", JVal::number(s.hourOfDay()));
    return o;
  }
  if (op == "save") return opSave(s, req, st);
  if (op == "load" || op == "load_fixture") return opLoad(s, dataDir, req, st);
  if (op == "craft") return opCraft(s, req, st);
  if (op == "place") return opPlace(s, req, st);
  if (op == "tick") return opTick(s, req, false, 0, st);
  if (op == "chop_until")
    return opTick(s, req, true, static_cast<int>(argNum(req, "limit", 2000.0)),
                  st);
  bool handled = false;
  JVal r = opInventory(s, op, req, st, handled);
  if (handled) return r;
  st = core::Status::err("PARSE_ERROR", "неизвестная операция: " + op);
  return JVal::null();
}

}  // namespace cli end
