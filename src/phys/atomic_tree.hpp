#pragma once
// atomic_tree.hpp — атомное дерево: пружинный ствол из сегментов, крона из
// листовых атомов, осыпающаяся листва на земле. Реакция на удар и ветер.
#include <array>
#include <cstdint>
#include <vector>

#include "atom_world.hpp"
#include "materials.hpp"
#include "math2d.hpp"

namespace phys {

struct ShedLeaf {
  Vec2 pos{0.0, 0.0};
  Vec2 vel{0.0, 0.0};
  double size = 2.0;
  double alpha = 1.0;
  double age = 0.0;
  double life = 2.4;
  double phase = 0.0;
  bool active = false;
};

// Ствол: цепочка узлов от корня вверх; каждый узел — пружинный угол.
class AtomicTree {
 public:
  static constexpr int kTrunkNodes = 6;
  static constexpr int kLeafAtoms = 160;
  static constexpr int kShedMax = 96;

  Vec2 base{600.0, 0.0};
  double scale = 1.0;
  double trunkH = 150.0;
  double lean = 0.0;       // общий наклон ствола, рад
  double leanVel = 0.0;
  double bend = 0.0;       // изгиб верхушки
  double bendVel = 0.0;
  double sway = 0.0;       // фаза колыхания кроны
  double hitFlash = 0.0;   // 0..1 вспышка попадания
  Vec2 node[kTrunkNodes];
  Bone leafBone;
  std::array<ShedLeaf, kShedMax> shed;
  int leafCount = 0;
  std::vector<Atom> leaves;  // крона: позиции следуют за узлом кроны
  Rng rng{4242ull};
  MaterialPreset matWood = presetTreeWood();
  MaterialPreset matLeaf = presetTreeLeaf();

  void reset(Vec2 pos, double treeScale, std::uint64_t seed);
  void buildLeaves();
  // Удар по стволу: импульс наклона, вспышка, осыпание листвы.
  void applyHit(Vec2 hitPoint, Vec2 dir, double force);
  // Порыв ветра: трясёт крону и сбрасывает листья.
  void applyGust(Vec2 dir, double force);
  void step(double dt, const Wind& wind, double time);
  Vec2 crown() const;

 private:
  void stepLeaves(double dt, const Wind& wind, double time);
  void stepShed(double dt, const Wind& wind);
  void shedOne(double windX);
};

}  // namespace phys // end
