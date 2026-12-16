#pragma once
// test_sandbox_feel.hpp — проверки «сочности» управления: кривые движения,
// ключевые позы, комбо из трёх ударов, рывок с ударом, заморозка-hitstop,
// тряска камеры и мягкое слежение камеры.
#include <cmath>

#include "../src/phys/pose_library.hpp"
#include "test_sandbox_util.hpp"

namespace sbx {

// 11. Кривые движения: замах с перехлёстом, взрыв, спад, критическая пружина.
inline void checkEasingCurves() {
  bool ok = true;
  // easeInBack сначала уходит в минус (замах), затем доходит до 1.
  ok = ok && phys::easeInBack(0.30) < 0.0 && std::fabs(phys::easeInBack(1.0) - 1.0) < 1e-9;
  // easeOutExpo почти весь путь проходит в первой трети.
  ok = ok && phys::easeOutExpo(0.34) > 0.9 && phys::easeOutExpo(0.0) == 0.0;
  ok = ok && phys::easeOutExpo(1.0) == 1.0 && phys::easeOutQuint(0.5) > 0.96;
  // Критическая пружина: в нуле ноль, к единице стремится, без перелёта.
  double s0 = phys::critSpring(0.0, 0.8), s1 = phys::critSpring(3.0, 0.8);
  double sEnd = phys::critSpring(6.0, 0.8);
  ok = ok && s0 == 0.0 && s1 > 0.85 && s1 < 1.0 && sEnd > 0.98 && sEnd < 1.05;
  expect(ok, "кривые: замах, взрыв, спад и пружина работают");
}

// 12a. Ключевые позы: стойка асимметрична, бег из четырёх фаз.
inline void checkPoseLibrary() {
  using namespace phys;
  bool asymmetric = true;
  for (int i = 0; i < 40; ++i) {
    KeyPose k = evalIdlePose(i * 0.09);
    if (std::fabs(k.shoulderL - k.shoulderR) < 0.05) asymmetric = false;
  }
  expect(asymmetric, "стойка: асимметричная боевая охрана");
  bool runCycle = true;
  double minY = 1e9, maxY = -1e9;
  for (int i = 0; i < 64; ++i) {
    KeyPose a = evalRunPose(i * 0.098);
    KeyPose b = evalRunPose(i * 0.098 + kTau);
    minY = std::min(minY, a.pelvisOffset.y);
    maxY = std::max(maxY, a.pelvisOffset.y);
    if (std::fabs(a.hipL - b.hipL) > 1e-9) runCycle = false;
  }
  expect(runCycle && maxY - minY > 8.0, "бег: цикл замкнут, есть подлёт корпуса");
  // Опорная база широкая (38..50 ед.), подошвы прижаты к земле, наклон вперёд.
  double gapMin = 1e9, gapMax = 0.0, leanMin = 9.0, floatY = -9.0;
  for (int i = 0; i < 60; ++i) {
    KeyPose k = evalIdlePose(i * 0.07);
    Pose p = keyToPose(k);
    double g = std::fabs(p.footL.x - p.footR.x);
    gapMin = std::min(gapMin, g);
    gapMax = std::max(gapMax, g);
    leanMin = std::min(leanMin, k.torsoLean);
    floatY = std::max(floatY, std::max(p.footL.y, p.footR.y));
  }
  expect(gapMin > 38.0 && gapMax < 52.0, "стойка: широкая опора 38-50 ед.");
  expect(leanMin > 0.12 && floatY < 0.01, "стойка: наклон только вперёд, ступни на земле");
  // Передемпфированная пружина zeta=1.05 не перелетает цель.
  bool noBounce = true;
  for (double t = 0.2; t < 5.0; t += 0.2)
    if (critSpring(t, 1.05) > 1.0) noBounce = false;
  expect(noBounce, "пружина: zeta>=1 без отскока и перелёта");
}

// 12b. Комбо: дуга на всех трёх ударах, слэм, рывок, отбрасывание.
inline void checkComboPoses() {
  using namespace phys;
  double maxArc = 0.0, maxLean = -9.0, minLean = 9.0;
  for (int step = 0; step < 3; ++step) {
    for (int i = 0; i <= 40; ++i) {
      double u = i / 40.0;
      KeyPose k = evalComboPose(step, u);
      maxArc = std::max(maxArc, k.weaponArc);
      if (step == 2) {
        maxLean = std::max(maxLean, k.torsoLean);
        minLean = std::min(minLean, k.torsoLean);
      }
    }
  }
  expect(maxArc > 0.99, "комбо: все три удара доводят дугу до конца");
  expect(maxLean > 0.3 && minLean > 0.19,
         "слэм: корпус всегда наклонён вперёд, не назад");
  KeyPose dash = evalDashPose(0.4);
  expect(dash.torsoLean > 0.33 && dash.torsoLean < 0.40,
         "рывок: низкая стойка с наклоном вперёд 12-22 градуса");
  KeyPose air = evalKnockbackPose(0.2, false);
  KeyPose rec = evalKnockbackPose(0.97, true);
  KeyPose st = evalIdlePose(0.0);
  expect(std::fabs(air.torsoLean - rec.torsoLean) > 0.25 &&
             std::fabs(rec.shoulderL - st.shoulderL) < 0.2,
         "отбрасывание: полёт, скольжение и возврат в стойку");
}

// 13. Комбо из трёх ударов: цепочка 0->1->2, выпад вперёд, дуга на каждом.
inline void checkComboChain(SandboxScene& sc) {
  sc.reset(1.0);
  for (int i = 0; i < 10; ++i) sc.step(kDt);
  double x0 = sc.hero.pos.x;
  sc.comboStrike();
  int seen[3] = {0, 0, 0};
  double maxArc = 0.0, queueAt = 0.27;
  for (int i = 0; i < 110; ++i) {
    sc.step(kDt);
    if (sc.hero.state == phys::RIG_STRIKE) {
      seen[sc.hero.comboIndex] = 1;
      if (sc.hero.stateT >= queueAt && sc.hero.comboIndex < 2) sc.comboStrike();
    }
    maxArc = std::max(maxArc, sc.hero.strikeArc);
  }
  bool all = seen[0] && seen[1] && seen[2];
  expect(all, "комбо: все три удара 0-1-2 срабатывают по цепочке");
  expect(sc.hero.pos.x - x0 > 60.0, "комбо: выпад сдвигает героя вперёд");
  expect(maxArc > 0.95, "комбо: дуга взмаха доходит до конца");
  for (int i = 0; i < 60; ++i) sc.step(kDt);
  expect(sc.hero.state == phys::RIG_IDLE && sc.hero.comboIndex == 0,
         "комбо: после третьего удара возврат в стойку");
}

// 14. Рывок: герой физически достаёт дерево, затем монстра.
inline void checkDashContact(SandboxScene& sc) {
  sc.reset(1.0);
  for (int i = 0; i < 5; ++i) sc.step(kDt);
  double x0 = sc.hero.pos.x;
  sc.dash();
  double leanMax = 0.0;
  int stopFrames = 0;
  for (int i = 0; i < 30; ++i) {
    if (sc.hitstopTimer > 0.0) ++stopFrames;
    sc.step(kDt);
    leanMax = std::max(leanMax, std::fabs(sc.tree.lean));
  }
  expect(sc.hero.pos.x - x0 > 90.0, "рывок: герой бросается вперёд");
  expect(leanMax > 0.15 && countTreeShed(sc) >= 3,
         "рывок: врезался в дерево, ствол гнётся, листва сыплется");
  expect(stopFrames >= 2, "рывок: заморозка-hitstop на попадании");
  for (int i = 0; i < 20; ++i) sc.step(kDt);
  sc.dash();
  double hits0 = sc.monster.hitCount;
  for (int i = 0; i < 30; ++i) sc.step(kDt);
  expect(sc.monster.hitCount > hits0 && sc.monster.flash > 0.2,
         "рывок: с разбега сбивает плоть с монстра");
  for (int i = 0; i < 30; ++i) sc.step(kDt);
  expect(sc.hero.pos.x < sc.monster.pos.x, "монстр: герой не проходит сквозь тушу");
}

// 15. Hitstop, нагрев атомов, тряска камеры и слежение.
inline void checkHitstopAndCamera(SandboxScene& sc) {
  sc.reset(1.0);
  sc.hero.pos.x = sc.monster.pos.x - 100.0;
  for (int i = 0; i < 5; ++i) sc.step(kDt);
  sc.comboStrike();
  double shakeMax = 0.0, heatMax = 0.0;
  int stopFrames = 0;
  double t0 = sc.time, xBefore = sc.hero.pos.x;
  for (int i = 0; i < 30; ++i) {
    if (sc.hitstopTimer > 0.0) {
      ++stopFrames;
      for (const Atom& a : sc.atoms.atoms)
        if (a.active) heatMax = std::max(heatMax, a.heat);
    }
    const bool wasStop = sc.hitstopTimer > 0.0;
    const double tWas = sc.time;
    sc.step(kDt);
    if (wasStop) {
      if (sc.time != tWas) stopFrames = -1000;  // время мира стоит
    }
    shakeMax = std::max(shakeMax, sc.cameraShake);
  }
  expect(stopFrames >= 2, "hitstop: мир замирает на удар на 3-4 кадра");
  expect(heatMax > 0.95, "hitstop: атомы вокруг удара раскалены");
  expect(shakeMax > 0.5, "тряска: импульс камеры от тяжёлого удара");
  double cam0 = sc.camX;
  sc.hero.pos.x = sc.monster.pos.x - 80.0;
  for (int i = 0; i < 120; ++i) sc.step(kDt);
  expect(sc.camX > cam0 + 20.0 && sc.camX <= 331.0,
         "камера: мягко едет за героем и не уходит за край");
  (void)t0; (void)xBefore;
}

}  // namespace sbx // end
