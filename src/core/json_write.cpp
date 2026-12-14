// json_write.cpp — запись JVal в текст: float %.6g, целые без точки, ключи по порядку.
#include "json.hpp"

#include <cmath>
#include <cstdio>

namespace core {

namespace {

void esc(std::string& out, const std::string& s) {
  out.push_back('"');
  for (unsigned char c : s) {
    switch (c) {
      case '"': out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default:
        if (c < 0x20) {
          char buf[8];
          std::snprintf(buf, sizeof(buf), "\\u%04x", c);
          out += buf;
        } else {
          out.push_back(static_cast<char>(c));
        }
    }
  }
  out.push_back('"');
}

void numTo(std::string& out, const JVal& v) {
  char buf[48];
  if (v.isUint) {
    std::snprintf(buf, sizeof(buf), "%llu", v.uval);
  } else if (v.isInt) {
    std::snprintf(buf, sizeof(buf), "%lld", v.ival);
  } else if (!std::isfinite(v.num)) {
    std::snprintf(buf, sizeof(buf), "0");
  } else if (v.num == static_cast<double>(static_cast<long long>(v.num)) &&
             v.num > -1e15 && v.num < 1e15) {
    std::snprintf(buf, sizeof(buf), "%lld", static_cast<long long>(v.num));
  } else {
    std::snprintf(buf, sizeof(buf), "%.6g", v.num);
  }
  out += buf;
}

void writeTo(std::string& out, const JVal& v) {
  switch (v.type) {
    case JVal::NUL: out += "null"; break;
    case JVal::NUM: numTo(out, v); break;
    case JVal::BOOL: out += v.b ? "true" : "false"; break;
    case JVal::STR: esc(out, v.str); break;
    case JVal::ARR:
      out.push_back('[');
      for (std::size_t k = 0; k < v.arr.size(); ++k) {
        if (k) out.push_back(',');
        writeTo(out, v.arr[k]);
      }
      out.push_back(']');
      break;
    case JVal::OBJ:
      out.push_back('{');
      for (std::size_t k = 0; k < v.obj.size(); ++k) {
        if (k) out.push_back(',');
        esc(out, v.obj[k].first);
        out.push_back(':');
        writeTo(out, v.obj[k].second);
      }
      out.push_back('}');
      break;
  }
}

}  // namespace

std::string writeJson(const JVal& v) {
  std::string out;
  out.reserve(256);
  writeTo(out, v);
  return out;
}

}  // namespace core
