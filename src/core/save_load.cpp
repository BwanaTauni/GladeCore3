// save_load.cpp — чтение сохранения v1 с проверкой полей и понятными ошибками.
#include "save.hpp"

#include <fstream>
#include <sstream>

#include "json.hpp"

namespace core {

namespace {

Status readFile(const std::string& path, std::string& out) {
  std::ifstream in(path, std::ios::binary);
  if (!in) return Status::err("IO_ERROR", "не открывается файл " + path);
  std::ostringstream ss;
  ss << in.rdbuf();
  out = ss.str();
  return Status::Ok();
}

Status loadInv(const JVal& o, Inventory& inv, const Tuning& tun) {
  inv.init(tun.totalSlots());
  if (!o.isObj()) return Status::err("PARSE_ERROR", "сохранение: нет inventory");
  const JVal* sel = o.find("selected");
  inv.selected = sel ? sel->asInt() : 0;
  const JVal* arr = o.find("slots");
  if (!arr || !arr->isArr())
    return Status::err("PARSE_ERROR", "сохранение: нет inventory.slots");
  for (std::size_t i = 0; i < arr->arr.size() && i < inv.slots.size(); ++i) {
    const JVal& e = arr->arr[i];
    if (e.isNull()) continue;
    const JVal* id = e.find("id");
    const JVal* cnt = e.find("count");
    if (!id || !cnt)
      return Status::err("PARSE_ERROR", "сохранение: битая ячейка инвентаря");
    inv.slots[i] = Slot{id->asStr(), cnt->asInt()};
  }
  return Status::Ok();
}

void loadEquip(const JVal& o, Equipment& eq) {
  eq.clear();
  if (!o.isObj()) return;
  for (int i = 0; i < EQ_COUNT; ++i) {
    const JVal* v = o.find(equipSlotId(i));
    if (v && v->isStr() && !v->asStr().empty()) eq.slots[i] = v->asStr();
  }
}

void fillDrop(const JVal& e, Entity& en) {
  const JVal* it = e.find("item");
  const JVal* lk = e.find("lock");
  const JVal* vx = e.find("vx");
  const JVal* vy = e.find("vy");
  en.item = it ? it->asStr() : std::string();
  en.lock = lk ? static_cast<float>(lk->num) : 0.f;
  en.vel = Vec2{vx ? static_cast<float>(vx->num) : 0.f,
                vy ? static_cast<float>(vy->num) : 0.f};
  en.radius = 2.f;
  en.state = EntState::IDLE;
}

void fillSolid(const JVal& e, GameSession& s, Entity& en) {
  const JVal* hp = e.find("hp");
  const JVal* st = e.find("state");
  const JVal* rot = e.find("rot");
  const JVal* ft = e.find("fall_t");
  en.hp = hp ? static_cast<float>(hp->num) : 0.f;
  en.state = st ? entStateFromName(st->asStr()) : EntState::STANDING;
  en.rot = rot ? static_cast<float>(rot->num) : 0.f;
  en.fallT = ft ? static_cast<float>(ft->num) : 0.f;
  const ObjDef* def = s.reg.object(objTypeName(en.type));
  en.radius = def ? def->radius : 6.f;
}

Status loadEnts(const JVal& arr, GameSession& s, int& maxId) {
  if (!arr.isArr()) return Status::err("PARSE_ERROR", "сохранение: нет entities");
  s.world.entities.clear();
  for (const auto& e : arr.arr) {
    const JVal* id = e.find("id");
    const JVal* type = e.find("type");
    const JVal* x = e.find("x");
    const JVal* y = e.find("y");
    if (!id || !type || !x || !y)
      return Status::err("PARSE_ERROR", "сохранение: битая сущность");
    Entity en;
    en.id = id->asInt();
    en.type = objTypeFromName(type->asStr());
    en.pos = Vec2{static_cast<float>(x->num), static_cast<float>(y->num)};
    if (en.type == ObjType::DROP) fillDrop(e, en);
    else fillSolid(e, s, en);
    if (en.id > maxId) maxId = en.id;
    s.world.entities.push_back(en);
  }
  return Status::Ok();
}

Status loadHeader(const JVal& root, GameSession& s) {
  const JVal* ver = root.find("version");
  if (!ver || !ver->isNum())
    return Status::err("PARSE_ERROR", "сохранение: нет версии");
  if (ver->asInt() != kSaveVersion)
    return Status::err("PARSE_ERROR", "сохранение: версия " +
                                          std::to_string(ver->asInt()) +
                                          " не поддерживается");
  const JVal* seed = root.find("seed");
  const JVal* clockS = root.find("clock_s");
  const JVal* rng = root.find("rng");
  const JVal* pl = root.find("player");
  if (!seed || !clockS || !rng || !pl)
    return Status::err("PARSE_ERROR", "сохранение: неполный заголовок");
  const JVal* px = pl->find("x");
  const JVal* py = pl->find("y");
  if (!px || !py) return Status::err("PARSE_ERROR", "сохранение: нет player.x/y");
  s.newGame(static_cast<unsigned int>(seed->asU64()));
  s.clock = static_cast<float>(clockS->num);
  s.rng.s = rng->asU64();
  if (s.rng.s == 0) s.rng.s = 88172645463325252ull;
  s.player.pos = Vec2{static_cast<float>(px->num), static_cast<float>(py->num)};
  const JVal* fx = pl->find("fx");
  const JVal* fy = pl->find("fy");
  if (fx && fy) {
    Vec2 fdir{static_cast<float>(fx->num), static_cast<float>(fy->num)};
    if (len(fdir) > 1e-4f) s.player.facing = norm(fdir);
  }
  const JVal* day = root.find("day");
  if (day) s.day = day->asInt(1);
  const JVal* tick = root.find("tick");
  if (tick) s.tickNo = tick->asInt(0);
  return Status::Ok();
}

}  // namespace

Status loadSession(GameSession& s, const std::string& path) {
  std::string text;
  Status f = readFile(path, text);
  if (!f.ok) return f;
  JsonError je;
  JVal root = parseJson(text, je);
  if (!je.ok)
    return Status::err("PARSE_ERROR", "битый файл сохранения " + path + ": " +
                                          je.msg + " (позиция " +
                                          std::to_string(je.pos) + ")");
  Status h = loadHeader(root, s);
  if (!h.ok) return h;
  const JVal* invJ = root.find("inventory");
  const JVal* eqJ = root.find("equipment");
  const JVal* entsJ = root.find("entities");
  if (!invJ || !eqJ || !entsJ)
    return Status::err("PARSE_ERROR", "сохранение: неполный состав");
  Status si = loadInv(*invJ, s.inv, s.tun);
  if (!si.ok) return si;
  loadEquip(*eqJ, s.equip);
  int maxId = s.world.nextId - 1;
  Status se = loadEnts(*entsJ, s, maxId);
  if (!se.ok) return se;
  s.world.nextId = maxId + 1;
  const JVal* nid = root.find("next_id");
  if (nid && nid->asInt() > s.world.nextId) s.world.nextId = nid->asInt();
  s.world.boundsW = s.reg.layout.boundsW > 0.f ? s.reg.layout.boundsW : 1400.f;
  s.world.boundsH = s.reg.layout.boundsH > 0.f ? s.reg.layout.boundsH : 900.f;
  s.player.pos = clampBox(s.player.pos, s.world.margin + s.player.radius,
                          s.world.margin + s.player.radius,
                          s.world.boundsW - s.world.margin - s.player.radius,
                          s.world.boundsH - s.world.margin - s.player.radius);
  if (!finite2(s.player.pos))
    s.player.pos = Vec2{s.world.boundsW * 0.5f, s.world.boundsH * 0.5f};
  return Status::Ok();
}

}  // namespace core end
