// corecli.cpp — построчный JSON-протокол stdin -> stdout поверх ядра GladeCore.
#include <iostream>
#include <string>

#include "../src/core/json.hpp"
#include "../src/core/session.hpp"
#include "corecli_ops.hpp"

namespace {

std::string replyOk(const core::JVal& data) {
  core::JVal r = core::JVal::object();
  r.set("ok", core::JVal::boolean(true));
  r.set("data", data);
  return core::writeJson(r);
}

std::string replyErr(const std::string& code, const std::string& msg) {
  core::JVal r = core::JVal::object();
  r.set("ok", core::JVal::boolean(false));
  r.set("error", core::JVal::string(code + ": " + msg));
  return core::writeJson(r);
}

bool readLine(const std::string& line, core::JVal& out, std::string& err) {
  core::JsonError je;
  out = core::parseJson(line, je);
  if (!je.ok) {
    err = "битая строка запроса: " + je.msg + " (позиция " +
          std::to_string(je.pos) + ")";
    return false;
  }
  if (!out.isObj() || out.find("op") == nullptr) {
    err = "в запросе нет поля op";
    return false;
  }
  return true;
}

}  // namespace

int main(int argc, char** argv) {
  std::string dataDir = "data";
  for (int i = 1; i + 1 < argc; ++i)
    if (std::string(argv[i]) == "--data-dir") dataDir = argv[i + 1];
  core::GameSession session;
  core::Status ds = session.loadData(dataDir);
  if (!ds.ok) {
    std::cout << replyErr(ds.code, ds.msg) << "\n";
    return 1;
  }
  session.newGame(20261215u);
  std::string line;
  while (std::getline(std::cin, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    bool blank = true;
    for (char c : line)
      if (c != ' ' && c != '\t') blank = false;
    if (blank) continue;
    core::JVal req;
    std::string perr;
    if (!readLine(line, req, perr)) {
      std::cout << replyErr("PARSE_ERROR", perr) << "\n";
      continue;
    }
    core::Status st = core::Status::Ok();
    core::JVal data = cli::runOp(session, dataDir, req, st);
    if (st.ok) {
      std::cout << replyOk(data) << "\n";
    } else {
      std::cout << replyErr(st.code, st.msg) << "\n";
    }
    std::cout.flush();
  }
  return 0;
}
