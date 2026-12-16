#pragma once
// test_sandbox_util.hpp — помощники проверок песочницы: ожидание с печатью,
// средние расстояния атомов, счётчики листвы, травы и разлёта монстра.
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "../src/phys/sandbox_scene.hpp"

namespace sbx {

using phys::Atom;
using phys::SandboxScene;

inline const double kDt = 1.0 / 60.0;
inline int g_fail = 0;

inline void expect(bool ok, const char* name) {
  std::printf("%s %s\n", ok ? "OK  " : "FAIL", name);
  if (!ok) ++g_fail;
}

// Среднее расстояние атомов героя до таза и доля атомов дальше 170 ед.
inline double meanAtomDist(const SandboxScene& sc, double& farFrac) {
  double sum = 0.0;
  int n = 0, far = 0;
  for (const Atom& a : sc.atoms.atoms) {
    if (!a.active) continue;
    double d = phys::len(a.pos - sc.hero.pelvis);
    sum += d;
    if (d > 170.0) ++far;
    ++n;
  }
  farFrac = n > 0 ? static_cast<double>(far) / n : 1.0;
  return n > 0 ? sum / n : 0.0;
}

inline int countLifeAtoms(const SandboxScene& sc) {
  int n = 0;
  for (const Atom& a : sc.atoms.atoms)
    if (a.active && a.maxLife > 0.0) ++n;
  return n;
}

inline int countTreeShed(const SandboxScene& sc) {
  int n = 0;
  for (const phys::ShedLeaf& s : sc.tree.shed) n += s.active ? 1 : 0;
  return n;
}

inline double meanMonsterSpread(const SandboxScene& sc) {
  double sum = 0.0;
  for (const Atom& a : sc.monster.mesh.atoms)
    sum += phys::len(a.pos - sc.monster.mesh.anchorOf(a));
  return sc.monster.mesh.atoms.empty()
             ? 0.0
             : sum / static_cast<double>(sc.monster.mesh.atoms.size());
}

inline int grassCrushed(const SandboxScene& sc) {
  int c = 0;
  for (const phys::GrassBlade& b : sc.grass.blades) c += b.crush > 0.1 ? 1 : 0;
  return c;
}

}  // namespace sbx // end
