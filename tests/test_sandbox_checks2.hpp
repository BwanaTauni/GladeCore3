#pragma once
// test_sandbox_checks2.hpp — проверки песочницы (продолжение): дерево, монстр,
// масштаб героя, порыв ветра и выгрузка сцены в JSON.
#include <cmath>
#include <string>

#include "../src/phys/sandbox_export.hpp"
#include "test_sandbox_util.hpp"

namespace sbx {

// 7. Дерево: удар гнёт ствол, листва осыпается, дерево выпрямляется.
inline void checkTree(SandboxScene& sc) {
  sc.reset(1.0);
  for (int i = 0; i < 30; ++i) sc.step(kDt);
  sc.tree.applyHit(sc.tree.base + phys::Vec2{0.0, -120.0},
                   phys::Vec2{1.0, -0.2}, 500.0);
  double maxLean = 0.0, maxFlash = 0.0;
  int shedMax = 0;
  for (int i = 0; i < 120; ++i) {
    sc.step(kDt);
    maxLean = std::max(maxLean, std::fabs(sc.tree.lean));
    maxFlash = std::max(maxFlash, sc.tree.hitFlash);
    shedMax = std::max(shedMax, countTreeShed(sc));
  }
  expect(maxLean > 0.05, "дерево: ствол наклонился от удара");
  expect(maxFlash > 0.5, "дерево: вспышка попадания");
  expect(shedMax >= 4, "дерево: листва осыпалась");
  for (int i = 0; i < 240; ++i) sc.step(kDt);
  expect(std::fabs(sc.tree.lean) < 0.05, "дерево: ствол вернулся в покой");
}

// 8. Монстр: отшатывание, разлёт плоти, сборка обратно.
inline void checkMonster(SandboxScene& sc) {
  sc.reset(1.0);
  for (int i = 0; i < 30; ++i) sc.step(kDt);
  double spread0 = meanMonsterSpread(sc);
  sc.hitMonster();
  double maxSpread = 0.0, maxRecoil = 0.0, maxMFlash = 0.0;
  for (int i = 0; i < 45; ++i) {
    sc.step(kDt);
    maxSpread = std::max(maxSpread, meanMonsterSpread(sc));
    maxRecoil = std::max(maxRecoil, sc.monster.recoil);
    maxMFlash = std::max(maxMFlash, sc.monster.flash);
  }
  expect(maxSpread > spread0 + 8.0, "монстр: плоть разлетелась от удара");
  expect(maxRecoil > 0.4 && maxMFlash > 0.5,
         "монстр: отшатнулся и вспыхнул");
  for (int i = 0; i < 300; ++i) sc.step(kDt);
  expect(meanMonsterSpread(sc) < spread0 + 4.0, "монстр: плоть собралась");
  expect(sc.monster.recoil < 0.1 && sc.monster.flash < 0.1,
         "монстр: вернулся в покой");
}

// 9. Масштаб героя: 0.35..1.15, рост и облако пересобираются.
inline void checkScale(SandboxScene& sc) {
  sc.reset(0.4);
  for (int i = 0; i < 30; ++i) sc.step(kDt);
  double smallH = sc.hero.pos.y - sc.hero.head.y;
  sc.setHeroScale(1.1);
  for (int i = 0; i < 30; ++i) sc.step(kDt);
  double bigH = sc.hero.pos.y - sc.hero.head.y;
  expect(bigH > smallH * 2.0, "масштаб: рост следует за ползунком");
  expect(sc.heroAtomCount() >= 420, "масштаб: облако пересобрано");
}

// 10. Порыв ветра и выгрузка JSON.
inline void checkGustAndExport(SandboxScene& sc) {
  sc.reset(1.0);
  for (int i = 0; i < 20; ++i) sc.step(kDt);
  double wind0 = sc.wind.vec.x;
  sc.gust();
  sc.step(kDt);
  expect(sc.wind.vec.x > wind0 + 60.0, "порыв: ветер резко усилился");
  double leanMax = 0.0;
  for (int i = 0; i < 120; ++i) {
    sc.step(kDt);
    leanMax = std::max(leanMax, std::fabs(sc.tree.lean));
  }
  expect(leanMax > 0.05, "порыв: дерево гнётся");
  std::string js = phys::exportSceneJson(sc);
  bool ok = js.size() > 4000 && js.front() == '{' && js.back() == '}' &&
            js.find("\"hero\"") != std::string::npos &&
            js.find("\"monster\"") != std::string::npos &&
            js.find("\"grass\"") != std::string::npos &&
            js.find("\"tree\"") != std::string::npos;
  expect(ok, "выгрузка JSON: все разделы на месте");
}

}  // namespace sbx // end
