// json_parse.cpp — разбор JSON в JVal с понятными ошибками (файл + позиция).
#include "json.hpp"

#include <cerrno>
#include <cstdlib>

namespace core {

const std::string& JVal::asStr() const {
  static const std::string kEmpty;
  return type == STR ? str : kEmpty;
}

const JVal* JVal::find(const char* key) const {
  if (type != OBJ) return nullptr;
  for (const auto& kv : obj)
    if (kv.first == key) return &kv.second;
  return nullptr;
}

JVal& JVal::set(const std::string& key, JVal v) {
  if (type != OBJ) type = OBJ;
  for (auto& kv : obj) {
    if (kv.first == key) {
      kv.second = std::move(v);
      return kv.second;
    }
  }
  obj.emplace_back(key, std::move(v));
  return obj.back().second;
}

namespace {

JVal intOrDouble(const std::string& tok, bool plain) {
  if (plain && !tok.empty() && tok[0] != '+') {
    char* end = nullptr;
    errno = 0;
    if (tok[0] == '-') {
      long long v = std::strtoll(tok.c_str(), &end, 10);
      if (errno == 0 && end && *end == 0) return JVal::integer(v);
    } else {
      unsigned long long u = std::strtoull(tok.c_str(), &end, 10);
      if (errno == 0 && end && *end == 0)
        return u <= 9223372036854775807ull
                   ? JVal::integer(static_cast<long long>(u))
                   : JVal::uinteger(u);
    }
  }
  return JVal::number(std::strtod(tok.c_str(), nullptr));
}

void utf8Append(std::string& out, unsigned cp) {
  if (cp < 0x80) {
    out.push_back(static_cast<char>(cp));
  } else if (cp < 0x800) {
    out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  } else {
    out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
    out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  }
}

struct Parser {
  const std::string& t;
  std::size_t i = 0;
  JsonError& err;

  Parser(const std::string& text, JsonError& e) : t(text), err(e) {}

  void ws() {
    while (i < t.size() &&
           (t[i] == ' ' || t[i] == '\n' || t[i] == '\r' || t[i] == '\t'))
      ++i;
  }
  bool fail(const char* m) {
    err.ok = false;
    err.msg = m;
    err.pos = static_cast<int>(i);
    return false;
  }
  bool lit(const char* s) {
    std::size_t n = 0;
    while (s[n]) ++n;
    if (t.compare(i, n, s) != 0) return fail("неожиданный литерал");
    i += n;
    return true;
  }
  bool hex4(unsigned& v) {
    if (i + 4 > t.size()) return fail("обрыв \\u");
    v = 0;
    for (int k = 0; k < 4; ++k) {
      char c = t[i++];
      v <<= 4;
      if (c >= '0' && c <= '9') v |= static_cast<unsigned>(c - '0');
      else if (c >= 'a' && c <= 'f') v |= static_cast<unsigned>(c - 'a' + 10);
      else if (c >= 'A' && c <= 'F') v |= static_cast<unsigned>(c - 'A' + 10);
      else return fail("битая цифра \\u");
    }
    return true;
  }
  bool uniEscape(std::string& out) {
    unsigned cp = 0;
    if (!hex4(cp)) return false;
    if (cp >= 0xD800 && cp <= 0xDBFF && i + 6 <= t.size() && t[i] == '\\' &&
        t[i + 1] == 'u') {
      i += 2;
      unsigned lo = 0;
      if (!hex4(lo)) return false;
      cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
    }
    utf8Append(out, cp);
    return true;
  }
  bool escape(std::string& out, char e) {
    switch (e) {
      case '"': out.push_back('"'); return true;
      case '\\': out.push_back('\\'); return true;
      case '/': out.push_back('/'); return true;
      case 'b': out.push_back('\b'); return true;
      case 'f': out.push_back('\f'); return true;
      case 'n': out.push_back('\n'); return true;
      case 'r': out.push_back('\r'); return true;
      case 't': out.push_back('\t'); return true;
      case 'u': return uniEscape(out);
      default: return fail("неизвестная escape-последовательность");
    }
  }
  bool str(std::string& out) {
    if (i >= t.size() || t[i] != '"') return fail("ждалась строка");
    ++i;
    while (i < t.size()) {
      char c = t[i++];
      if (c == '"') return true;
      if (c == '\\') {
        if (i >= t.size() || !escape(out, t[i++])) return false;
      } else {
        out.push_back(c);
      }
    }
    return fail("строка не закрыта");
  }
  bool num(JVal& out) {
    std::size_t start = i;
    if (i < t.size() && (t[i] == '-' || t[i] == '+')) ++i;
    bool any = false;
    while (i < t.size() && t[i] >= '0' && t[i] <= '9') { ++i; any = true; }
    bool plain = true;
    if (i < t.size() && t[i] == '.') {
      plain = false;
      ++i;
      while (i < t.size() && t[i] >= '0' && t[i] <= '9') { ++i; any = true; }
    }
    if (any && i < t.size() && (t[i] == 'e' || t[i] == 'E')) {
      plain = false;
      ++i;
      if (i < t.size() && (t[i] == '-' || t[i] == '+')) ++i;
      while (i < t.size() && t[i] >= '0' && t[i] <= '9') ++i;
    }
    if (!any) return fail("битое число");
    out = intOrDouble(t.substr(start, i - start), plain);
    return true;
  }
  bool value(JVal& out, int depth);
  bool arr(JVal& out) {
    ++i;
    out = JVal::array();
    ws();
    if (i < t.size() && t[i] == ']') { ++i; return true; }
    while (true) {
      JVal v;
      ws();
      if (!value(v, 1)) return false;
      out.arr.push_back(std::move(v));
      ws();
      if (i < t.size() && t[i] == ',') { ++i; continue; }
      if (i < t.size() && t[i] == ']') { ++i; return true; }
      return fail("ждалась ',' или ']'");
    }
  }
  bool obj(JVal& out) {
    ++i;
    out = JVal::object();
    ws();
    if (i < t.size() && t[i] == '}') { ++i; return true; }
    while (true) {
      std::string key;
      ws();
      if (!str(key)) return false;
      ws();
      if (i >= t.size() || t[i] != ':') return fail("ждалось ':'");
      ++i;
      JVal v;
      if (!value(v, 1)) return false;
      out.obj.emplace_back(std::move(key), std::move(v));
      ws();
      if (i < t.size() && t[i] == ',') { ++i; continue; }
      if (i < t.size() && t[i] == '}') { ++i; return true; }
      return fail("ждалась ',' или '}'");
    }
  }
};

bool Parser::value(JVal& out, int depth) {
  if (depth > 64) return fail("слишком глубокая вложенность");
  ws();
  if (i >= t.size()) return fail("неожиданный конец текста");
  char c = t[i];
  if (c == '{') return obj(out);
  if (c == '[') return arr(out);
  if (c == '"') {
    std::string s;
    if (!str(s)) return false;
    out = JVal::string(s);
    return true;
  }
  if (c == 't' || c == 'f' || c == 'n') {
    if (c == 't' && lit("true")) { out = JVal::boolean(true); return true; }
    if (c == 'f' && lit("false")) { out = JVal::boolean(false); return true; }
    if (c == 'n' && lit("null")) { out = JVal::null(); return true; }
    return false;
  }
  return num(out);
}

}  // namespace

JVal parseJson(const std::string& text, JsonError& err) {
  err.ok = true;
  err.msg.clear();
  err.pos = 0;
  Parser p(text, err);
  JVal v;
  if (!p.value(v, 0)) return JVal::null();
  p.ws();
  if (p.i != text.size()) {
    p.fail("лишние символы после JSON");
    return JVal::null();
  }
  return v;
}

}  // namespace core
