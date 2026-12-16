#pragma once
// pose_library.hpp — библиотека ключевых поз и кривых движения (game feel):
// замах с перехлёстом, взрывной удар, критическая пружина, три фазы стойки,
// четыре фазы бега, трёххитовое комбо, рывок и баллистическое отбрасывание.
#include "humanoid_pose.hpp"

namespace phys {

// Ключевая поза: нормированные углы суставов и смещения (x вперёд, y вниз).
struct KeyPose {
  Vec2 pelvisOffset{0.0, 0.0};  // смещение таза от нейтральной высоты
  double torsoLean = 0.0;       // наклон корпуса вперёд, рад
  double headTilt = 0.0;        // добавка наклона головы, рад
  double shoulderL = 0.0;       // угол плеча левой руки (atan2, y вниз), рад
  double shoulderR = 0.0;       // угол плеча правой руки, рад
  double elbowL = 0.0;          // сгиб локтя левой руки, рад
  double elbowR = 0.0;          // сгиб локтя правой руки, рад
  double hipL = 0.0;            // угол бедра левой ноги от вертикали, рад
  double hipR = 0.0;            // угол бедра правой ноги, рад
  double kneeL = 0.0;           // сгиб колена левой ноги, рад
  double kneeR = 0.0;           // сгиб колена правой ноги, рад
  double weaponArc = 0.0;       // доля пройденной дуги взмаха 0..1
};

// Кривые движения: замах с перехлёстом, взрывной удар, резкий спад, пружина.
double easeInBack(double t);
double easeOutExpo(double t);
double easeOutQuint(double t);
double critSpring(double t, double zeta);

// Наборы ключевых поз по фазам.
KeyPose evalIdlePose(double t);
KeyPose evalRunPose(double cycle);
KeyPose evalComboPose(int comboStep, double u);
KeyPose evalDashPose(double u);
KeyPose evalKnockbackPose(double u, bool grounded);

// Смешение поз и перевод ключевой позы в локальные суставы скелета.
KeyPose blendKeyPose(const KeyPose& a, const KeyPose& b, double t);
Pose keyToPose(const KeyPose& k);

}  // namespace phys // end
