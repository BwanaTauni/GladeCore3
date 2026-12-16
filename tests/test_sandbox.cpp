// test_sandbox.cpp — автоматическая проверка песочницы: устойчивость сцены,
// рождение и угасание мигающих атомов в покое, разлёт и сборка после удара,
// примятая трава под ступнёй, реакция дерева и монстра на импульс.
#include "test_sandbox_checks.hpp"
#include "test_sandbox_checks2.hpp"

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
  std::printf("%s\n", sbx::g_fail == 0 ? "ИТОГ: все проверки пройдены"
                                       : "ИТОГ: есть провалы");
  return sbx::g_fail == 0 ? 0 : 1;
}
