// test_sandbox.cpp — автоматическая проверка песочницы: устойчивость сцены,
// рождение и угасание мигающих атомов в покое, разлёт и сборка после удара,
// примятая трава под ступнёй, реакция дерева и монстра на импульс,
// кривые движения, библиотека поз, комбо 1-2-3, рывок, hitstop и камера,
// передняя дуга удара, сгиб колена вперёд и возврат в домашнюю стойку.
#include "test_sandbox_checks.hpp"
#include "test_sandbox_checks2.hpp"
#include "test_sandbox_feel.hpp"

namespace sbx {

// 16. Активный удар: кисть строго в передней (+X) полусфере, перед грудью.
inline void checkSlashFrontArc(SandboxScene& sc) {
  sc.reset(1.0);
  sc.hero.homeGlide = false;
  for (int i = 0; i < 10; ++i) sc.step(kDt);
  sc.comboStrike();
  bool front = true, seen = false;
  for (int i = 0; i < 30; ++i) {
    sc.step(kDt);
    double u = sc.hero.strikeU;
    if (u < 0.22 || u > 0.38) continue;
    seen = true;
    if (sc.hero.handR.x <= sc.hero.chest.x) front = false;
  }
  expect(seen && front, "удар: кисть перед грудью на всей активной дуге");
}

// 17. Колено: полюс {-n.y, n.x} даёт сгиб вперёд (+X) у обеих ног.
inline void checkForwardKnee(SandboxScene& sc) {
  sc.reset(1.0);
  sc.hero.homeGlide = false;
  for (int i = 0; i < 20; ++i) sc.step(kDt);
  const phys::HumanoidRig& h = sc.hero;
  auto pole = [](phys::Vec2 hip, phys::Vec2 ankle, phys::Vec2 knee) {
    phys::Vec2 d = ankle - hip;
    double l = phys::len(d);
    phys::Vec2 n = l > 1e-6 ? d * (1.0 / l) : phys::Vec2{0.0, 1.0};
    return phys::dot(knee - (hip + ankle) * 0.5, phys::Vec2{-n.y, n.x});
  };
  expect(pole(h.hipR, h.ankleR, h.kneeR) > 0.0,
         "колено: правая нога сгибается вперёд");
  expect(pole(h.hipL, h.ankleL, h.kneeL) > 0.0,
         "колено: левая нога сгибается вперёд");
}

// 18. Возврат домой: 0.28 с easeOutCubic, обе стопы на groundY.
inline void checkHomeReturn(SandboxScene& sc) {
  sc.reset(1.0);
  sc.hero.homeGlide = true;
  expect(std::fabs(sc.hero.homeX - 140.0f) < 1e-6, "стойка: homeX = 140");
  expect(phys::easeOutCubic(0.5) > 0.8 && phys::easeOutCubic(1.0) == 1.0,
         "возврат: easeOutCubic без перелёта");
  sc.setMode(phys::RIG_RUN);
  for (int i = 0; i < 60; ++i) sc.step(kDt);
  expect(std::fabs(sc.hero.pos.x - sc.hero.homeX) > 20.0,
         "бег: герой ушёл от дома");
  sc.setMode(phys::RIG_IDLE);
  for (int i = 0; i < 24; ++i) sc.step(kDt);
  expect(std::fabs(sc.hero.pos.x - sc.hero.homeX) < 1.0,
         "возврат: приход к homeX за 0.28 с");
  expect(std::fabs(sc.hero.pos.y - sc.hero.groundY) < 1e-6 &&
         std::fabs(sc.hero.footL.y - sc.hero.groundY) < 1e-6 &&
         std::fabs(sc.hero.footR.y - sc.hero.groundY) < 1e-6,
         "возврат: обе стопы на groundY");
}

}  // namespace sbx // end

int main() {
  sbx::SandboxScene sc;
  // Старые проверки считают, что выпад остаётся на месте: возврат выключен.
  sc.hero.homeGlide = false;
  sbx::checkFill(sc);
  sbx::checkStability(sc);
  sbx::checkIdleCycle(sc);
  sbx::checkKnockback(sc);
  sbx::checkStrike(sc);
  sbx::checkRunGrass(sc);
  sbx::checkTree(sc);
  sbx::checkMonster(sc);
  sbx::checkScale(sc);
  sbx::checkGustAndExport(sc);
  sbx::checkEasingCurves();
  sbx::checkPoseLibrary();
  sbx::checkComboPoses();
  sbx::checkComboChain(sc);
  sbx::checkDashContact(sc);
  sbx::checkHitstopAndCamera(sc);
  sbx::checkSlashFrontArc(sc);
  sbx::checkForwardKnee(sc);
  sbx::checkHomeReturn(sc);
  std::printf("%s\n", sbx::g_fail == 0 ? "ИТОГ: все проверки пройдены"
                                       : "ИТОГ: есть провалы");
  return sbx::g_fail == 0 ? 0 : 1;
}
