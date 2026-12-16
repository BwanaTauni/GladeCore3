#pragma once
// atomic_monster.hpp — громила из ~260 тёмных и угольных атомов: 9 костей,
// дыхание в покое, отшатывание от удара, разлёт плоти и сборка обратно.
#include "atomic_mesh.hpp"

namespace phys {

class AtomicMonster {
 public:
  enum NodeId {
    N_PELVIS = 0, N_CHEST, N_HEAD, N_SHOULDER_L, N_SHOULDER_R,
    N_ARM_L, N_ARM_R, N_FOOT_L, N_FOOT_R, N_COUNT
  };
  static constexpr int kBodyAtoms = 200;
  static constexpr int kAuraAtoms = 60;

  double scale = 1.0;
  Vec2 pos{780.0, 0.0};
  double face = -1.0;      // смотрит на героя (влево)
  double breath = 0.0;     // фаза дыхания
  double recoil = 0.0;     // 0..1 отшатнулся от удара
  double flash = 0.0;      // 0..1 разлёт плоти после удара
  double hitCount = 0;
  AtomicMesh mesh;
  MaterialPreset matCore = presetMonsterCore();
  MaterialPreset matAura = presetMonsterAura();

  void reset(Vec2 pos, double monsterScale, std::uint64_t seed);
  void buildBody();
  // Удар: отшатывание, разлёт плоти, всплеск углей.
  void applyHit(Vec2 hitPoint, Vec2 dir, double force);
  void step(double dt, const Wind& wind, double time);
  // Поставить кости по фазе дыхания и отшатывания.
  void layoutNodes(double time);
};

}  // namespace phys // end
