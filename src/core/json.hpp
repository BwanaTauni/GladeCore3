#pragma once
// json.hpp — маленький JSON для данных и сохранений: порядок ключей сохраняется.
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace core {

struct JVal {
  enum Type { NUL, NUM, BOOL, STR, ARR, OBJ };
  Type type = NUL;
  double num = 0.0;
  long long ival = 0;
  unsigned long long uval = 0;
  bool isInt = false;
  bool isUint = false;
  bool b = false;
  std::string str;
  std::vector<JVal> arr;
  std::vector<std::pair<std::string, JVal>> obj;

  static JVal null() { return JVal(); }
  static JVal number(double v) {
    JVal j;
    j.type = NUM;
    j.num = v;
    return j;
  }
  static JVal integer(long long v) {
    JVal j;
    j.type = NUM;
    j.num = static_cast<double>(v);
    j.ival = v;
    j.isInt = true;
    return j;
  }
  static JVal uinteger(unsigned long long v) {
    JVal j;
    j.type = NUM;
    j.num = static_cast<double>(v);
    j.uval = v;
    j.isUint = true;
    return j;
  }
  static JVal boolean(bool v) {
    JVal j;
    j.type = BOOL;
    j.b = v;
    return j;
  }
  static JVal string(const std::string& s) {
    JVal j;
    j.type = STR;
    j.str = s;
    return j;
  }
  static JVal array() {
    JVal j;
    j.type = ARR;
    return j;
  }
  static JVal object() {
    JVal j;
    j.type = OBJ;
    return j;
  }

  bool isNum() const { return type == NUM; }
  bool isStr() const { return type == STR; }
  bool isArr() const { return type == ARR; }
  bool isObj() const { return type == OBJ; }
  bool isNull() const { return type == NUL; }
  double asNum(double def = 0.0) const {
    if (type != NUM) return def;
    if (isInt) return static_cast<double>(ival);
    if (isUint) return static_cast<double>(uval);
    return num;
  }
  int asInt(int def = 0) const {
    if (type != NUM) return def;
    if (isInt) return static_cast<int>(ival);
    if (isUint) return static_cast<int>(uval);
    return static_cast<int>(num);
  }
  long long asI64(long long def = 0) const {
    if (type != NUM) return def;
    if (isInt) return ival;
    if (isUint) return static_cast<long long>(uval);
    return static_cast<long long>(num);
  }
  unsigned long long asU64(unsigned long long def = 0) const {
    if (type != NUM) return def;
    if (isUint) return uval;
    if (isInt) return static_cast<unsigned long long>(ival);
    return static_cast<unsigned long long>(num);
  }
  const std::string& asStr() const;
  const JVal* find(const char* key) const;
  JVal& set(const std::string& key, JVal v);
  void push(JVal v) { arr.push_back(std::move(v)); }
  std::size_t size() const {
    return type == ARR ? arr.size() : (type == OBJ ? obj.size() : 0);
  }
  const JVal& at(std::size_t i) const { return arr[i]; }
};

struct JsonError {
  bool ok = true;
  std::string msg;
  int pos = 0;
};

JVal parseJson(const std::string& text, JsonError& err);
std::string writeJson(const JVal& v);

}  // namespace core
