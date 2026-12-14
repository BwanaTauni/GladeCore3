// registry_load.cpp — чтение data/*.json и сборка справочников Registry.
#include "registry.hpp"

#include <fstream>
#include <sstream>

#include "json.hpp"

namespace core {

double ItemDef::mod(const std::string& key) const {
  for (const auto& kv : mods)
    if (kv.first == key) return kv.second;
  return 0.0;
}

const ItemDef* Registry::item(const std::string& id) const {
  for (const auto& it : items)
    if (it.id == id) return &it;
  return nullptr;
}

const RecipeDef* Registry::recipe(const std::string& id) const {
  for (const auto& r : recipes)
    if (r.id == id) return &r;
  return nullptr;
}

const ObjDef* Registry::object(const std::string& type) const {
  for (const auto& o : objects)
    if (o.type == type) return &o;
  return nullptr;
}

const SlotDef* Registry::slot(const std::string& id) const {
  for (const auto& s : slots)
    if (s.id == id) return &s;
  return nullptr;
}

namespace {

bool readText(const std::string& path, std::string& out, std::string& err) {
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    err = "не открывается файл " + path;
    return false;
  }
  std::ostringstream ss;
  ss << in.rdbuf();
  out = ss.str();
  return true;
}

JVal loadJsonOrFail(const std::string& path, std::vector<std::string>& errs,
                    bool& ok) {
  std::string text, err;
  JsonError je;
  if (!readText(path, text, err)) {
    errs.push_back(err);
    ok = false;
    return JVal::null();
  }
  JVal v = parseJson(text, je);
  if (!je.ok) {
    errs.push_back("битый JSON " + path + ": " + je.msg + " (позиция " +
                   std::to_string(je.pos) + ")");
    ok = false;
    return JVal::null();
  }
  return v;
}

void readCost(const JVal* arr, std::vector<CostPart>& out) {
  if (!arr || !arr->isArr()) return;
  for (const auto& e : arr->arr) {
    CostPart c;
    c.id = e.find("id") ? e.find("id")->asStr() : std::string();
    c.count = e.find("count") ? e.find("count")->asInt() : 0;
    out.push_back(c);
  }
}

void readItems(const JVal& root, Registry& reg) {
  const JVal* arr = root.find("items");
  if (!arr || !arr->isArr()) return;
  for (const auto& e : arr->arr) {
    ItemDef it;
    it.id = e.find("id") ? e.find("id")->asStr() : "";
    it.name = e.find("name") ? e.find("name")->asStr() : "";
    it.kind = e.find("kind") ? e.find("kind")->asStr() : "";
    it.maxStack = e.find("max_stack") ? e.find("max_stack")->asInt(1) : 1;
    it.hidden = e.find("hidden") && e.find("hidden")->b;
    if (const JVal* sl = e.find("slots"); sl && sl->isArr())
      for (const auto& s : sl->arr) it.slots.push_back(s.asStr());
    if (const JVal* md = e.find("mods"); md && md->isObj())
      for (const auto& kv : md->obj) it.mods.emplace_back(kv.first, kv.second.num);
    if (const JVal* vis = e.find("visual"); vis && vis->isObj())
      if (const JVal* sh = vis->find("shape")) it.shape = sh->asStr();
    reg.items.push_back(it);
  }
}

void readSlots(const JVal& root, Registry& reg) {
  const JVal* arr = root.find("slots");
  if (!arr || !arr->isArr()) return;
  for (const auto& e : arr->arr) {
    SlotDef s;
    s.id = e.find("id") ? e.find("id")->asStr() : "";
    s.name = e.find("name") ? e.find("name")->asStr() : "";
    reg.slots.push_back(s);
  }
}

void readRecipes(const JVal& root, Registry& reg) {
  const JVal* arr = root.find("recipes");
  if (!arr || !arr->isArr()) return;
  for (const auto& e : arr->arr) {
    RecipeDef r;
    r.id = e.find("id") ? e.find("id")->asStr() : "";
    r.outId = e.find("out") ? e.find("out")->asStr() : "";
    r.outCount = e.find("out_count") ? e.find("out_count")->asInt(1) : 1;
    r.station = e.find("station") ? e.find("station")->asStr() : "";
    readCost(e.find("needs"), r.needs);
    reg.recipes.push_back(r);
  }
}

void readObjectDef(const std::string& type, const JVal& e, ObjDef& o) {
  o.type = type;
  o.hp = e.find("hp") ? e.find("hp")->asInt() : 0;
  o.radius = e.find("radius") ? static_cast<float>(e.find("radius")->num) : 0.f;
  if (const JVal* d = e.find("drop"); d && d->isObj()) {
    o.dropItem = d->find("item") ? d->find("item")->asStr() : "";
    o.dropMin = d->find("min") ? d->find("min")->asInt() : 0;
    o.dropMax = d->find("max") ? d->find("max")->asInt() : 0;
  }
  o.fallMs = e.find("fall_ms") ? e.find("fall_ms")->asInt() : 0;
  o.swayImpulse =
      e.find("sway_impulse") ? static_cast<float>(e.find("sway_impulse")->num)
                             : 0.f;
  if (const JVal* c = e.find("crown"); c && c->isObj()) {
    o.crownW = c->find("w") ? c->find("w")->asInt() : 0;
    o.crownH = c->find("h") ? c->find("h")->asInt() : 0;
  }
  o.footprint = e.find("footprint") ? e.find("footprint")->asInt() : 0;
  readCost(e.find("build_cost"), o.buildCost);
  o.interactRadius =
      e.find("interact_radius")
          ? static_cast<float>(e.find("interact_radius")->num)
          : 0.f;
  if (const JVal* l = e.find("lamp"); l && l->isObj()) {
    o.lampRadius = l->find("radius") ? static_cast<float>(l->find("radius")->num)
                                     : 0.f;
    o.lampColor = l->find("color") ? l->find("color")->asStr() : "";
    o.lampFlicker = l->find("flicker")
                        ? static_cast<float>(l->find("flicker")->num)
                        : 0.f;
  }
}

void readObjects(const JVal& root, Registry& reg) {
  if (const JVal* objs = root.find("objects"); objs && objs->isObj())
    for (const auto& kv : objs->obj) {
      ObjDef o;
      readObjectDef(kv.first, kv.second, o);
      reg.objects.push_back(o);
    }
  if (const JVal* lay = root.find("layout"); lay && lay->isObj()) {
    if (const JVal* b = lay->find("bounds"); b && b->isArr() && b->size() >= 2) {
      reg.layout.boundsW = static_cast<float>(b->at(0).num);
      reg.layout.boundsH = static_cast<float>(b->at(1).num);
    }
    if (const JVal* s = lay->find("player_start"); s && s->isArr() &&
                                                    s->size() >= 2) {
      reg.layout.start = Vec2{static_cast<float>(s->at(0).num),
                              static_cast<float>(s->at(1).num)};
    }
    if (const JVal* t = lay->find("trees"); t && t->isArr())
      for (const auto& p : t->arr)
        if (p.isArr() && p.size() >= 2)
          reg.layout.trees.push_back(Vec2{static_cast<float>(p.at(0).num),
                                          static_cast<float>(p.at(1).num)});
  }
}

}  // namespace

Status Registry::load(const std::string& dataDir) {
  items.clear();
  slots.clear();
  recipes.clear();
  objects.clear();
  layout = Layout{};
  std::vector<std::string> errs;
  bool ok = true;
  const std::string dir = dataDir + "/";
  JVal itemsJ = loadJsonOrFail(dir + "items.json", errs, ok);
  JVal slotsJ = loadJsonOrFail(dir + "slots.json", errs, ok);
  JVal recipesJ = loadJsonOrFail(dir + "recipes.json", errs, ok);
  JVal objectsJ = loadJsonOrFail(dir + "world_objects.json", errs, ok);
  if (!ok) {
    error_ = errs.empty() ? "данные не загружены" : errs[0];
    return Status::err("IO_ERROR", error_);
  }
  readItems(itemsJ, *this);
  readSlots(slotsJ, *this);
  readRecipes(recipesJ, *this);
  readObjects(objectsJ, *this);
  Status v = validateRegistry(*this);
  if (!v.ok) {
    error_ = v.msg;
    return v;
  }
  return Status::Ok();
}

}  // namespace core end
