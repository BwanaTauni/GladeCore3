#pragma once
// actor_rig.hpp — процедурный скелет героя (~170 px при scale = 1 в буфере FHD):
// стойка 3/4, широкий бег, трёхфазный замах и плащ из семи сегментов.
#include "../core/math2d.hpp"
#include "../core/player.hpp"
#include "wind.hpp"

namespace phys {

struct ActorRig {
  static const int kCapeSegs = 7;
  float scale = 1.0f;        // 1.0 — полный герой ~170 px (масштабируется целиком)
  int state = 0;             // 0 стойка, 1 бег, 2 замах
  float runK = 0.f;          // 0..1 вес бега
  float chopK = 0.f;         // 0..1 вес замаха
  float idleT = 0.f;         // время стойки: покачивание и охрана
  float gait = 0.f;          // фаза бега (рад), набегает от пройденного пути
  core::Vec2 pos{0.f, 0.f};
  core::Vec2 prevVel{0.f, 0.f};
  core::Vec2 accel{0.f, 0.f};
  core::Vec2 lean{0.f, 0.f}; // наклон торса (грудь минус таз)
  core::Vec2 leanVel{0.f, 0.f};
  float bobY = 0.f;
  float bobVel = 0.f;
  float face = 1.f;          // разворот 3/4: +1 вправо, -1 влево
  core::Vec2 lookDir{0.f, -1.f};
  core::Vec2 hip{0.f, 0.f};
  core::Vec2 chest{0.f, 0.f};
  core::Vec2 head{0.f, 0.f};
  core::Vec2 shoulderL{0.f, 0.f};
  core::Vec2 shoulderR{0.f, 0.f};
  core::Vec2 kneeL{0.f, 0.f};
  core::Vec2 kneeR{0.f, 0.f};
  core::Vec2 ankleL{0.f, 0.f};
  core::Vec2 ankleR{0.f, 0.f};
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
  float swingAngle = -1.05f;  // мировой угол оружия
  float swingArc = 0.f;       // доля дуги удара 0..1
  core::Vec2 recoil{0.f, 0.f};
  core::Vec2 recoilVel{0.f, 0.f};
  core::Vec2 cape[kCapeSegs];
  core::Vec2 capeVel[kCapeSegs];
  bool init = false;

  // Сброс в стартовую точку: стойка 3/4, плащ свисает вдоль спины.
  void reset(core::Vec2 startPos);
  // Шаг скелета: dt зажимается в [0.0001; 0.05]; режимы стойка/бег/замах.
  void update(float dt, const core::Player& pl, core::Vec2 aimWorld,
              const Wind& wind);
  // Отдача от удара: толчок корпуса и ближних сегментов плаща.
  void applyHitRecoil(core::Vec2 hitDir, float power);
};

}  // namespace phys // end
