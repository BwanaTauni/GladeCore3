#pragma once
// humanoid_pose.hpp — внутренние позы духа и сборка мировых суставов из позы.
#include "humanoid_rig.hpp"

namespace phys {

// Размеры скелета в единицах при scale = 1 (рост ~190).
inline constexpr double kHipH = 100.0;
inline constexpr double kSpine = 46.0;
inline constexpr double kNeck = 15.0;
inline constexpr double kHeadUp = 13.0;
inline constexpr double kShoulderHalf = 27.0;
inline constexpr double kShoulderDrop = 3.0;
inline constexpr double kHipHalf = 12.0;
inline constexpr double kUpperArm = 30.0;
inline constexpr double kThigh = 46.0;
inline constexpr double kAnkleH = 8.0;
inline constexpr double kTailSeg = 15.0;

// Поза в локальных координатах: x вперёд, y вниз, подошвы на y = 0.
struct Pose {
  Vec2 hip, chest, neck, head;
  Vec2 handL, handR;  // смещение кисти от плеча
  Vec2 footL, footR;  // подошва; y < 0 — поднята
};

inline double smooth01(double t) {
  t = clampd(t, 0.0, 1.0);
  return t * t * (3.0 - 2.0 * t);
}

Pose poseIdle(double t);
Pose poseRun(double g);
Pose poseStrike(double u, double& arc);
Pose poseTumble(double t);

// Хвост тумана: четыре звена тянутся за тазом, колышутся ветром и волной.
void tailStep(HumanoidRig& r, const Wind& wind, double dt, double time);
// Перенести позу в мир: зеркало лица, масштаб, опора pos.
void worldJoint(HumanoidRig& r, const Pose& p);
// Кувырк: повернуть тело вокруг таза на bodyAngle.
void rotateBody(HumanoidRig& r);
// Заполнить кости: точка и угол локальных осей каждого звена.
void fillBones(HumanoidRig& r);
// Кадры постановки ступней на землю.
void detectSteps(HumanoidRig& r);

}  // namespace phys // end
