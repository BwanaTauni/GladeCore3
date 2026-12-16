#pragma once
// sandbox_scene.hpp — единая сцена песочницы: герой-дух, трава, атомное дерево
// и атомный монстр на одной земле; ветер, порыв, комбо из трёх ударов, рывок,
// заморозка-hitstop, тряска камеры и мягкое слежение камеры по герою.
#include <cstdint>

#include "atomic_monster.hpp"
#include "atomic_tree.hpp"
#include "atom_world.hpp"
#include "grass_field.hpp"
#include "humanoid_rig.hpp"

namespace phys {

class SandboxScene {
 public:
  double time = 0.0;
  double gustT = 0.0;          // 1 -> 0 после «Порыв ветра»
  double groundY = 0.0;
  double hitstopTimer = 0.0;   // заморозка удара, с (0.055 на тяжёлом)
  double cameraShake = 0.0;    // импульс тряски камеры 0..1+
  double camX = 270.0;         // мягкое слежение камеры за героем
  Vec2 impactPoint{0.0, 0.0};  // точка удара для нагрева атомов в hitstop
  double impactRadius = 0.0;
  Wind wind;
  AtomWorld atoms;
  HumanoidRig hero;
  GrassField grass;
  AtomicTree tree;
  AtomicMonster monster;

  SandboxScene();
  // Сброс сцены: компактная расстановка герой 140, дерево 330, монстр 490.
  void reset(double heroScale);
  // Один шаг симуляции (dt зажимается в [0.0001; 0.05]).
  void step(double dt);
  // Масштаб героя 0.35..1.15: пересобрать облако атомов.
  void setHeroScale(double s);
  // Переключить состояние героя: RIG_IDLE / RIG_RUN / RIG_STRIKE (комбо).
  void setMode(int state);
  void comboStrike();  // «Комбо 1-2-3»: удар с продолжением в очередь
  void dash();         // «Рывок»: низкий бросок вперёд
  void knockback();    // «Пендаль босса»: запуск, кувырк, разлёт атомов
  void gust();         // «Порыв ветра»: ветер, тряска дерева, листья
  void hitMonster();   // «Удар по монстру»: импульс по туше
  double heroScale() const { return hero.scale; }
  int heroAtomCount() const { return atoms.countActive(); }

 private:
  bool dashHitDone = false;
  bool dashTreeDone = false;
  void updateWind(double dt);
  void updateCamera(double dt);
  void rebuildHeroAtoms();
  void handleStrike();
  void handleDashContact();
  void handleSteps();
  void triggerHitstop(double seconds, double shake, Vec2 at, double radius);
  void spikeHeat();
};

}  // namespace phys // end
