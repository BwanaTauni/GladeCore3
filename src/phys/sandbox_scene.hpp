#pragma once
// sandbox_scene.hpp — единая сцена песочницы: герой-дух, трава, атомное дерево
// и атомный монстр на одной земле; ветер, порывы, удар, отбрасывание.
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
  Wind wind;
  AtomWorld atoms;
  HumanoidRig hero;
  GrassField grass;
  AtomicTree tree;
  AtomicMonster monster;

  SandboxScene();
  // Сброс сцены: герой слева-по-центру, дерево центр-право, монстр справа.
  void reset(double heroScale);
  // Один шаг симуляции (dt зажимается в [0.0001; 0.05]).
  void step(double dt);
  // Масштаб героя 0.35..1.15: пересобрать облако атомов.
  void setHeroScale(double s);
  // Переключить состояние героя: RIG_IDLE / RIG_RUN / RIG_STRIKE.
  void setMode(int state);
  void knockback();    // «Пендаль босса»: запуск, кувырк, разлёт атомов
  void gust();         // «Порыв ветра»: ветер, тряска дерева, листья
  void hitMonster();   // «Удар по монстру»: импульс по туше
  double heroScale() const { return hero.scale; }
  int heroAtomCount() const { return atoms.countActive(); }

 private:
  void updateWind(double dt);
  void rebuildHeroAtoms();
  void handleStrike();
  void handleSteps();
};

}  // namespace phys // end
