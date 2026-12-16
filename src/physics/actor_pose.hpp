#pragma once
// actor_pose.hpp — позы героя в базовых единицах (~170 px): стойка 3/4, бег,
// трёхфазный удар и смешивание поз. Вперёд = +x, земля y = 0.
#include "../core/math2d.hpp"

namespace phys {

constexpr float kHipH = 27.5f;         // таз над землёй
constexpr float kChestUp = 15.f;       // грудь над тазом
constexpr float kHeadUp = 10.f;        // голова над грудью
constexpr float kShoulderHalf = 9.5f;  // полуширина плеч
constexpr float kShoulderDown = 2.2f;  // плечи ниже якоря груди
constexpr float kArmUpper = 8.5f;      // плечо -> локоть
constexpr float kThigh = 12.5f;        // бедро
constexpr float kAnkleH = 2.4f;        // щиколотка над ступнёй
constexpr float kCapePin = -4.6f;      // воротник над грудью
constexpr float kSwingIdle = -0.95f;   // покой оружия: остриё вперёд-вверх

struct Pose {
  core::Vec2 hip{0.f, -kHipH};
  core::Vec2 chest{2.2f, -(kHipH + kChestUp)};
  core::Vec2 head{3.8f, -(kHipH + kChestUp + kHeadUp)};
  core::Vec2 footL{-3.6f, 0.f};
  core::Vec2 footR{4.2f, 0.f};
  core::Vec2 handL{5.8f, 5.2f};
  core::Vec2 handR{11.2f, 3.2f};
  float swing = kSwingIdle;
};

// Стойка 3/4: боевая асимметрия, перенос веса, глубокое дыхание, охрана.
void poseIdle(float t, Pose& p);
// Бег: широкий шаг, встречное качание рук, подскок таза на толчке.
void poseRun(float g, float amp, Pose& p);
// Трёхфазный удар: 0..0.28 замах, 0.28..0.58 бросок, 0.58..1 возврат.
void poseChop(float u, Pose& p);
// Смешать две позы: суставы и угол оружия линейно.
Pose blendPose(const Pose& a, const Pose& b, float t);

}  // namespace phys // end
