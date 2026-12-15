#pragma once
// actor_rig.hpp — процедурный скелет героя (~50 px): наклон, походка, руки, шарф.
#include "../core/math2d.hpp"
#include "../core/player.hpp"
#include "wind.hpp"

namespace phys {

struct ActorRig {
  static const int kScarfSegs = 6;
  core::Vec2 pos{0.f, 0.f};
  core::Vec2 prevVel{0.f, 0.f};
  core::Vec2 accel{0.f, 0.f};
  core::Vec2 lean{0.f, 0.f};
  core::Vec2 leanVel{0.f, 0.f};
  float bobY = 0.f;
  float bobVel = 0.f;
  core::Vec2 lookDir{0.f, -1.f};
  core::Vec2 hip{0.f, 0.f};
  core::Vec2 chest{0.f, 0.f};
  core::Vec2 head{0.f, 0.f};
  core::Vec2 footL{0.f, 0.f};
  core::Vec2 footR{0.f, 0.f};
  float footLiftL = 0.f;
  float footLiftR = 0.f;
  bool plantedL = false;
  bool plantedR = false;
  core::Vec2 elbowL{0.f, 0.f};
  core::Vec2 elbowR{0.f, 0.f};
  core::Vec2 handL{0.f, 0.f};
  core::Vec2 handR{0.f, 0.f};
  float swingAngle = 0.f;
  float swingArc = 0.f;
  core::Vec2 recoil{0.f, 0.f};
  core::Vec2 recoilVel{0.f, 0.f};
  core::Vec2 scarf[kScarfSegs];
  core::Vec2 scarfVel[kScarfSegs];
  bool init = false;

  // Сброс в стартовую точку: шарф лежит от воротника вдоль {0, 1.8}.
  void reset(core::Vec2 startPos);
  // Шаг скелета: dt зажимается в [0.0001; 0.05], пружины наклона/дыхания.
  void update(float dt, const core::Player& pl, core::Vec2 aimWorld,
              const Wind& wind);
  // Отдача от удара: толчок корпуса и ближних сегментов шарфа.
  void applyHitRecoil(core::Vec2 hitDir, float power);
};

}  // namespace phys // end
