// sandbox_export.cpp — сборка JSON-снимка песочницы: числа с 2–3 знаками,
// без лишних пробелов; годится для покадровой сверки C++ и JS.
#include "sandbox_export.hpp"

#include <cstdio>

namespace phys {

namespace {

void num(std::string& o, double v) {
  char buf[40];
  std::snprintf(buf, sizeof(buf), "%.3f", v);
  o += buf;
}

void pt(std::string& o, Vec2 p) {
  o += '[';
  num(o, p.x);
  o += ',';
  num(o, p.y);
  o += ']';
}

void comma(std::string& o, int i) {
  if (i > 0) o += ',';
}

// Один атом: [x, y, size, alpha, heat, role].
void atom(std::string& o, const Atom& a, int i) {
  comma(o, i);
  o += '[';
  num(o, a.pos.x);
  o += ',';
  num(o, a.pos.y);
  o += ',';
  num(o, a.size);
  o += ',';
  num(o, a.alpha);
  o += ',';
  num(o, a.heat);
  o += ',';
  o += std::to_string(static_cast<int>(a.mat.roleTag));
  o += ']';
}

void heroJson(std::string& o, const SandboxScene& sc) {
  const HumanoidRig& h = sc.hero;
  o += "\"hero\":{\"state\":" + std::to_string(h.state);
  o += ",\"combo\":" + std::to_string(h.comboIndex);
  o += ",\"strikeArc\":";
  num(o, h.strikeArc);
  o += ",\"scale\":";
  num(o, h.scale);
  o += ",\"face\":";
  num(o, h.face);
  o += ",\"pos\":";
  pt(o, h.pos);
  o += ",\"pelvis\":";
  pt(o, h.pelvis);
  o += ",\"chest\":";
  pt(o, h.chest);
  o += ",\"head\":";
  pt(o, h.head);
  o += ",\"handR\":"; pt(o, h.handR);
  o += ",\"handL\":"; pt(o, h.handL);
  o += ",\"elbowR\":"; pt(o, h.elbowR);
  o += ",\"elbowL\":"; pt(o, h.elbowL);
  o += ",\"kneeR\":";
  pt(o, h.kneeR);
  o += ",\"kneeL\":";
  pt(o, h.kneeL);
  o += ",\"footR\":";
  pt(o, h.footR);
  o += ",\"footL\":";
  pt(o, h.footL);
  o += ",\"tail\":[";
  for (int i = 0; i < HumanoidRig::kTailSegs; ++i) {
    comma(o, i);
    pt(o, h.tail[i]);
  }
  o += "]}";
}

void grassJson(std::string& o, const SandboxScene& sc) {
  o += "\"grass\":[";
  for (int i = 0; i < sc.grass.count; ++i) {
    comma(o, i);
    o += '[';
    Vec2 root = sc.grass.pointOf(i, 0);
    num(o, root.x);
    o += ',';
    num(o, sc.grass.pointOf(i, 2).x);
    o += ',';
    num(o, sc.grass.pointOf(i, 2).y);
    o += ',';
    num(o, sc.grass.tipOf(i).x);
    o += ',';
    num(o, sc.grass.tipOf(i).y);
    o += ',';
    num(o, sc.grass.blades[static_cast<std::size_t>(i)].crush);
    o += ']';
  }
  o += ']';
}

void treeJson(std::string& o, const SandboxScene& sc) {
  const AtomicTree& t = sc.tree;
  o += "\"tree\":{\"lean\":";
  num(o, t.lean);
  o += ",\"flash\":";
  num(o, t.hitFlash);
  o += ",\"crown\":";
  pt(o, t.leafBone.pos);
  o += ",\"leaves\":[";
  for (std::size_t i = 0; i < t.leaves.size(); ++i) {
    comma(o, static_cast<int>(i));
    const Atom& a = t.leaves[i];
    o += '[';
    num(o, a.pos.x);
    o += ',';
    num(o, a.pos.y);
    o += ',';
    num(o, a.size);
    o += ',';
    num(o, a.alpha);
    o += ']';
  }
  o += "],\"shed\":[";
  int n = 0;
  for (const ShedLeaf& s : t.shed) {
    if (!s.active) continue;
    comma(o, n++);
    o += '[';
    num(o, s.pos.x);
    o += ',';
    num(o, s.pos.y);
    o += ',';
    num(o, s.size);
    o += ',';
    num(o, s.alpha);
    o += ']';
  }
  o += "]}";
}

void monsterJson(std::string& o, const SandboxScene& sc) {
  const AtomicMonster& m = sc.monster;
  o += "\"monster\":{\"recoil\":";
  num(o, m.recoil);
  o += ",\"flash\":";
  num(o, m.flash);
  o += ",\"body\":[";
  for (std::size_t i = 0; i < m.mesh.atoms.size(); ++i)
    atom(o, m.mesh.atoms[i], static_cast<int>(i));
  o += "],\"aura\":[";
  for (std::size_t i = 0; i < m.mesh.aura.size(); ++i)
    atom(o, m.mesh.aura[i], static_cast<int>(i));
  o += "]}";
}

void atomsJson(std::string& o, const SandboxScene& sc) {
  o += "\"atoms\":[";
  int n = 0;
  for (const Atom& a : sc.atoms.atoms) {
    if (!a.active) continue;
    atom(o, a, n++);
  }
  o += ']';
}

}  // namespace

std::string exportSceneJson(const SandboxScene& sc) {
  std::string o;
  o.reserve(65536);
  o += "{\"time\":";
  num(o, sc.time);
  o += ",\"wind\":[";
  num(o, sc.wind.vec.x);
  o += ',';
  num(o, sc.wind.gust);
  o += "],\"hitstop\":";
  num(o, sc.hitstopTimer);
  o += ",\"shake\":";
  num(o, sc.cameraShake);
  o += ",\"camX\":";
  num(o, sc.camX);
  o += ',';
  heroJson(o, sc);
  o += ',';
  atomsJson(o, sc);
  o += ',';
  grassJson(o, sc);
  o += ',';
  treeJson(o, sc);
  o += ',';
  monsterJson(o, sc);
  o += '}';
  return o;
}

}  // namespace phys // end
