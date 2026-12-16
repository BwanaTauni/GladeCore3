#pragma once
// atom_world.hpp — мир атомов песочницы: до 4096 частиц, пружины к костям,
// вихревой шум, рождение и угасание мигающих атомов, ударная волна.
#include <cstdint>
#include <vector>

#include "materials.hpp"
#include "math2d.hpp"

namespace phys {

// Кость скелета: точка в мировых единицах и угол поворота её локальных осей.
struct Bone {
  Vec2 pos{0.0, 0.0};
  double angle = 0.0;
};

// Ветер: ускорение и сила порыва 0..1 (для листвы и травы).
struct Wind {
  Vec2 vec{0.0, 0.0};
  double gust = 0.0;
};

struct Atom {
  Vec2 pos{0.0, 0.0};
  Vec2 vel{0.0, 0.0};
  Vec2 anchorOffset{0.0, 0.0};  // якорь в локальных осях кости (или кадр звена)
  int boneId = 0;
  MaterialPreset mat;
  double age = 0.0;
  double maxLife = 0.0;   // 0 — вечный атом скелета; >0 — мигающий
  double size = 2.0;      // текущий размер пикселя 1.0..5.0
  double alpha = 1.0;     // текущая прозрачность
  double heat = 0.0;      // 0..1 жар: свечение и след
  double phase = 0.0;     // фаза шума и мерцания
  double stun = 0.0;      // с >0 пружина ослаблена: атом летит и собирается
  bool active = false;
  bool oneShot = false;    // угас -> погаснуть навсегда (искры взмаха)
  double baseSize = 2.0;   // размер из материала до затухания
  double baseAlpha = 1.0;  // прозрачность из материала до затухания
};

class AtomWorld {
 public:
  static constexpr int kCapacity = 4096;
  double groundY = 0.0;  // плоскость земли: ниже неё атомы не проваливаются

  explicit AtomWorld(std::uint64_t seed = 12345ull);
  void reset(std::uint64_t seed);
  Atom& spawn(int boneId, Vec2 anchorOffset, const MaterialPreset& mat);
  void snapToBones(const Bone* bones, int boneCount);
  void step(double dt, const Bone* bones, int boneCount, const Wind& wind,
            double time);
  void applyBlastImpulse(Vec2 center, double radius, Vec2 dir, double force);
  int countActive() const;
  std::vector<Atom> atoms;
  Rng rng;

 private:
  int allocSlot();
  Vec2 anchorOf(const Atom& a, const Bone* bones, int boneCount) const;
  void stepAtom(Atom& a, const Bone* bones, int boneCount, const Wind& wind,
                double time, double dt);
  void respawn(Atom& a, const Bone* bones, int boneCount);
  void updateFade(Atom& a);
};

}  // namespace phys // end
