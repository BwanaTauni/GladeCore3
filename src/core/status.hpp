#pragma once
// status.hpp — единый результат операций ядра: код и понятный текст (без исключений).
#include <string>

namespace core {

struct Status {
  bool ok = true;
  std::string code;
  std::string msg;
  static Status Ok() { return Status{}; }
  static Status err(const std::string& c, const std::string& m) {
    Status s;
    s.ok = false;
    s.code = c;
    s.msg = m;
    return s;
  }
};

}  // namespace core
