#pragma once
// corecli_ops.hpp — протокол corecli поверх ядра: общие помощники и точки входа.
#include <string>

#include "../src/core/json.hpp"
#include "../src/core/session.hpp"

namespace cli {

using core::JVal;

inline double argNum(const JVal& req, const char* key, double def) {
  const JVal* v = req.find(key);
  return v && v->isNum() ? v->num : def;
}

inline std::string argStr(const JVal& req, const char* key,
                          const std::string& def) {
  const JVal* v = req.find(key);
  return v && v->isStr() ? v->asStr() : def;
}

inline bool argBool(const JVal& req, const char* key, bool def) {
  const JVal* v = req.find(key);
  if (!v) return def;
  if (v->type == JVal::BOOL) return v->b;
  if (v->isNum()) return v->num != 0.0;
  return def;
}

inline JVal numArr(float a, float b) {
  JVal arr = JVal::array();
  arr.push(JVal::number(a));
  arr.push(JVal::number(b));
  return arr;
}

JVal eventsJson(const core::EventQueue& q);
JVal dumpState(const core::GameSession& s);
JVal invJson(const core::Inventory& inv);
JVal equipJson(const core::Equipment& eq);
JVal statsJson(const core::GameSession& s);

// Операции: каждая возвращает данные ответа или пишет ошибку в st.
JVal opTick(core::GameSession& s, const JVal& req, bool untilLand, int limit,
            core::Status& st);
JVal opCraft(core::GameSession& s, const JVal& req, core::Status& st);
JVal opPlace(core::GameSession& s, const JVal& req, core::Status& st);
JVal opSave(core::GameSession& s, const JVal& req, core::Status& st);
JVal opLoad(core::GameSession& s, const std::string& dataDir, const JVal& req,
            core::Status& st);
JVal opInventory(core::GameSession& s, const std::string& op, const JVal& req,
                 core::Status& st, bool& handled);
JVal opNew(core::GameSession& s, const JVal& req);
JVal opSetPos(core::GameSession& s, const JVal& req);
JVal runOp(core::GameSession& s, const std::string& dataDir, const JVal& req,
           core::Status& st);

}  // namespace cli // end
