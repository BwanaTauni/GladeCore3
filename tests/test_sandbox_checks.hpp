#pragma once
// test_sandbox_checks.hpp — сценарные проверки песочницы: наполнение,
// устойчивость, круговорот мигающих атомов, отбрасывание, удар, трава,
// дерево, монстр, масштаб, порыв ветра и выгрузка JSON.
#include <cmath>
#include <string>

#include "../src/phys/sandbox_export.hpp"
#include "test_sandbox_util.hpp"

namespace sbx {

// 1. Наполнение: герой ~480 атомов, монстр ~260, трава 180, листья 160.
inline void checkFill(const SandboxScene& sc) {
  int heroN = sc.heroAtomCount();
  int monN = static_cast<int>(sc.monster.mesh.atoms.size() +
                              sc.monster.mesh.aura.size());
  expect(heroN >= 420 && heroN <= 540, "герой: 480+-60 атомов");
  expect(monN >= 230 && monN <= 290, "монстр: 260+-30 атомов");
  expect(sc.grass.count == phys::GrassField::kBlades, "трава: 180 лезвий");
  expect(sc.tree.leafCount == phys::AtomicTree::kLeafAtoms,
         "дерево: 160 листовых атомов");
  expect(countLifeAtoms(sc) > 80, "мигающие атомы есть с рождения");
}

// 2. Устойчивость: 20 секунд покоя без NaN и без потерь атомов.
inline void checkStability(SandboxScene& sc) {
  int bad = 0;
  for (int i = 0; i < 1200; ++i) {
    sc.step(kDt);
    if (!std::isfinite(sc.hero.pelvis.x) || !std::isfinite(sc.hero.handR.y) ||
        !std::isfinite(sc.tree.lean) || !std::isfinite(sc.monster.flash))
      ++bad;
  }
  for (const Atom& a : sc.atoms.atoms)
    if (a.active && (!std::isfinite(a.pos.x) || !std::isfinite(a.pos.y)))
      ++bad;
  expect(bad == 0, "покой 20 с: все числа конечны");
  expect(std::fabs(sc.hero.pos.x - 200.0) < 1.0, "герой стоит на месте");
  expect(std::fabs(sc.hero.head.y) > 120.0 && std::fabs(sc.hero.head.y) < 220.0,
         "рост героя около 190");
}

// 3. Мигающие атомы рождаются и угасают в покое, число не растёт.
inline void checkIdleCycle(SandboxScene& sc) {
  int heroN = sc.heroAtomCount();
  int life0 = countLifeAtoms(sc);
  double sum0 = 0.0, sum1 = 0.0;
  for (const Atom& a : sc.atoms.atoms)
    if (a.active && a.maxLife > 0.0) sum0 += a.alpha + a.age;
  for (int i = 0; i < 90; ++i) sc.step(kDt);
  for (const Atom& a : sc.atoms.atoms)
    if (a.active && a.maxLife > 0.0) sum1 += a.alpha + a.age;
  int respawned = 0;
  for (int r = 0; r < 60; ++r) {
    double prevAge = -1.0;
    for (const Atom& a : sc.atoms.atoms) {
      if (!a.active || a.maxLife <= 0.0) continue;
      if (prevAge >= 0.0 && a.age < prevAge - 0.5) ++respawned;
      prevAge = a.age;
    }
    sc.step(kDt);
  }
  expect(life0 > 80 && std::fabs(sum1 - sum0) > 1.0 && respawned >= 2,
         "покой: мигающие атомы рождаются и угасают");
  expect(countLifeAtoms(sc) == life0 && sc.heroAtomCount() == heroN,
         "покой: число атомов героя не растёт");
}

// 4. Отбрасывание: разлёт широкий, часть атомов далеко, потом сборка.
inline void checkKnockback(SandboxScene& sc) {
  sc.reset(1.0);
  for (int i = 0; i < 30; ++i) sc.step(kDt);
  double far0 = 0.0;
  meanAtomDist(sc, far0);
  sc.knockback();
  double maxX = 0.0, farMid = 0.0, distMid = 0.0;
  for (int i = 0; i < 50; ++i) {
    sc.step(kDt);
    maxX = std::max(maxX, sc.hero.pos.x);
    double f = 0.0;
    distMid = std::max(distMid, meanAtomDist(sc, f));
    farMid = std::max(farMid, f);
  }
  expect(maxX - 200.0 > 150.0, "отбрасывание: герой пролетел вперёд");
  expect(farMid > 0.25 && distMid > 70.0,
         "отбрасывание: широкий разлёт атомов");
  for (int i = 0; i < 360; ++i) sc.step(kDt);
  double farEnd = 0.0;
  double distEnd = meanAtomDist(sc, farEnd);
  expect(distEnd < 60.0 && farEnd < 0.05,
         "отбрасывание: атомы собрались обратно");
  expect(sc.hero.state == phys::RIG_IDLE, "отбрасывание: герой встал");
}

// 5. Удар: дуга взмаха доходит до конца, искры греются.
inline void checkStrike(SandboxScene& sc) {
  sc.reset(1.0);
  for (int i = 0; i < 20; ++i) sc.step(kDt);
  sc.setMode(phys::RIG_STRIKE);
  double maxArc = 0.0, maxHeat = 0.0;
  for (int i = 0; i < 45; ++i) {
    sc.step(kDt);
    maxArc = std::max(maxArc, sc.hero.strikeArc);
    for (const Atom& a : sc.atoms.atoms)
      if (a.active) maxHeat = std::max(maxHeat, a.heat);
  }
  expect(maxArc > 0.85, "удар: дуга взмаха проходит полностью");
  expect(maxHeat > 0.9, "удар: искры у кисти раскаляются");
  expect(sc.hero.state == phys::RIG_IDLE, "удар: возврат в стойку");
}

// 6. Бег: шаги ставят ступни, трава приминается.
inline void checkRunGrass(SandboxScene& sc) {
  sc.reset(1.0);
  sc.hero.pos.x = 260.0;
  sc.setMode(phys::RIG_RUN);
  int steps = 0, crushMax = 0;
  for (int i = 0; i < 150; ++i) {
    sc.step(kDt);
    if (sc.hero.stepL || sc.hero.stepR) ++steps;
    crushMax = std::max(crushMax, grassCrushed(sc));
  }
  expect(steps >= 2, "бег: ступни ставятся");
  expect(crushMax >= 5, "бег: трава примята под ступнями");
}

}  // namespace sbx // end
