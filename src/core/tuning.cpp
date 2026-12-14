// tuning.cpp — чтение data/tuning.json с понятными ошибками по ключам.
#include "tuning.hpp"

#include <fstream>
#include <sstream>

#include "json.hpp"

namespace core {

namespace {

struct Reader {
  const JVal* root = nullptr;
  Status err;

  bool num(const char* group, const char* key, double& out) {
    const JVal* g = root->find(group);
    if (!g || !g->isObj()) {
      err = Status::err("PARSE_ERROR",
                        std::string("tuning.json: нет раздела ") + group);
      return false;
    }
    const JVal* v = g->find(key);
    if (!v || !v->isNum()) {
      err = Status::err("PARSE_ERROR", std::string("tuning.json/") + group +
                                           "." + key + ": нет числа");
      return false;
    }
    out = v->num;
    return true;
  }
  int ival(const char* group, const char* key, int& out) {
    double v = 0.0;
    if (!num(group, key, v)) return 0;
    out = static_cast<int>(v);
    return out;
  }
  void fval(const char* group, const char* key, float& out) {
    double v = 0.0;
    if (!num(group, key, v)) return;
    out = static_cast<float>(v);
  }
};

void readPlayer(Reader& r, Tuning& t) {
  r.fval("player", "speed", t.playerSpeed);
  r.fval("player", "radius", t.playerRadius);
  r.fval("player", "reach_center", t.reachCenter);
  r.fval("chop", "swing_frac", t.swingFrac);
  r.ival("chop", "bare_damage", t.bareDamage);
  r.ival("chop", "base_interval_ms", t.baseIntervalMs);
  r.ival("chop", "swing_ms", t.swingMs);
}

void readDropBuild(Reader& r, Tuning& t) {
  r.fval("drop", "magnet_radius", t.magnetRadius);
  r.fval("drop", "magnet_delay_s", t.magnetDelayS);
  r.fval("drop", "magnet_speed", t.magnetSpeed);
  r.fval("drop", "pickup_radius", t.pickupRadius);
  r.ival("drop", "max_entities", t.maxEntities);
  r.ival("build", "snap", t.snap);
  r.fval("build", "ghost_follow_speed", t.ghostFollowSpeed);
}

void readInvDay(Reader& r, Tuning& t) {
  r.ival("inventory", "backpack_cols", t.bagCols);
  r.ival("inventory", "backpack_rows", t.bagRows);
  r.ival("inventory", "hotbar", t.hotbar);
  r.fval("day", "length_s", t.dayLengthS);
  r.fval("day", "start_hour", t.startHour);
  r.ival("grass", "count", t.grassCount);
  r.fval("grass", "quality", t.grassQuality);
  r.ival("particles", "max", t.maxParticles);
}

void readCamScreen(Reader& r, Tuning& t) {
  r.fval("camera", "follow_s", t.cameraFollowS);
  r.fval("camera", "offset_up", t.cameraOffsetUp);
  r.ival("screen", "internal_w", t.internalW);
  r.ival("screen", "internal_h", t.internalH);
  r.ival("screen", "window_w", t.windowW);
  r.ival("screen", "window_h", t.windowH);
}

Status sanity(const Tuning& t) {
  if (t.playerSpeed <= 0.f || t.playerRadius <= 0.f || t.reachCenter <= 0.f)
    return Status::err("PARSE_ERROR",
                       "tuning.json: размеры игрока должны быть > 0");
  if (t.snap <= 0)
    return Status::err("PARSE_ERROR", "tuning.json: build.snap <= 0");
  if (t.bagCols <= 0 || t.bagRows <= 0 || t.hotbar <= 0)
    return Status::err("PARSE_ERROR", "tuning.json: размеры инвентаря <= 0");
  if (t.swingMs <= 0 || t.baseIntervalMs <= 0)
    return Status::err("PARSE_ERROR", "tuning.json: время удара <= 0");
  if (t.internalW <= 0 || t.internalH <= 0)
    return Status::err("PARSE_ERROR", "tuning.json: размеры экрана <= 0");
  return Status::Ok();
}

}  // namespace

Status Tuning::load(const std::string& tuningPath) {
  std::ifstream in(tuningPath, std::ios::binary);
  if (!in)
    return Status::err("IO_ERROR", "не открывается файл " + tuningPath);
  std::ostringstream ss;
  ss << in.rdbuf();
  JsonError je;
  JVal root = parseJson(ss.str(), je);
  if (!je.ok)
    return Status::err("PARSE_ERROR", "битый JSON " + tuningPath + ": " +
                                          je.msg + " (позиция " +
                                          std::to_string(je.pos) + ")");
  Reader r{&root, Status::Ok()};
  readPlayer(r, *this);
  readDropBuild(r, *this);
  readInvDay(r, *this);
  readCamScreen(r, *this);
  if (!r.err.ok) return r.err;
  return sanity(*this);
}

}  // namespace core
