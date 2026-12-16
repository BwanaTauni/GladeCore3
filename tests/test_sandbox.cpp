// test_sandbox.cpp — автоматическая проверка песочницы: устойчивость сцены,
// рождение и угасание мигающих атомов в покое, разлёт и сборка после удара,
// примятая трава под ступнёй, реакция дерева и монстра на импульс,
// кривые движения, библиотека поз, комбо 1-2-3, рывок, hitstop и камера.
#include "test_sandbox_checks.hpp"
#include "test_sandbox_checks2.hpp"
#include "test_sandbox_feel.hpp"

int main() {
  sbx::SandboxScene sc;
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
  std::printf("%s\n", sbx::g_fail == 0 ? "ИТОГ: все проверки пройдены"
                                       : "ИТОГ: есть провалы");
  return sbx::g_fail == 0 ? 0 : 1;
}
