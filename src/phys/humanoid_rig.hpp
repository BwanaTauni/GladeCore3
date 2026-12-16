#pragma once
// humanoid_rig.hpp — скелет духа-героя ~190 ед. при scale = 1: 16 костей,
// состояния Idle / Run / Strike (трёххитовое комбо) / Dash / Knockback,
// выпад вперёд, хвост тумана из четырёх звеньев.
#include "atom_world.hpp"
#include "materials.hpp"
#include "math2d.hpp"

namespace phys {

enum RigState : int {
  RIG_IDLE = 0, RIG_RUN = 1, RIG_STRIKE = 2, RIG_KNOCKBACK = 3, RIG_DASH = 4
};

// Плавный возврат в домашнюю стойку: easeOutCubic без перелёта.
inline double easeOutCubic(double t) {
  double u = 1.0 - clampd(t, 0.0, 1.0);
  return 1.0 - u * u * u;
}

struct HumanoidRig {
  static constexpr int kTailSegs = 4;
  static constexpr int kBoneCount = 16;
  static constexpr double kReturnDur = 0.28;
  enum BoneId {
    B_PELVIS = 0, B_CHEST, B_NECK, B_HEAD,
    B_UARM_L, B_UARM_R, B_FARM_L, B_FARM_R,
    B_THIGH_L, B_THIGH_R, B_SHIN_L, B_SHIN_R,
    B_TAIL0, B_TAIL1, B_TAIL2, B_TAIL3
  };

  double scale = 1.0;          // 1.0 — рост ~190 ед.; 0.35..1.15 по вкусу
  Vec2 pos{0.0, 0.0};          // опора на земле (ступни); в полёте — высота
  Vec2 vel{0.0, 0.0};
  double face = 1.0;           // +1 вправо, -1 влево
  int state = RIG_IDLE;
  double stateT = 0.0;         // время в состоянии, с
  double idleT = 0.0;
  double gait = 0.0;           // фаза бега, рад
  double bodyAngle = 0.0;      // кувырк при отбрасывании
  Vec2 knockVel{0.0, 0.0};
  double knockSpin = 0.0;
  double runSpeed = 190.0;     // скорость бега, ед/с
  double runMinX = 70.0;       // коридор бега и границы песочницы
  double runMaxX = 330.0;
  double boundMinX = 30.0;
  double boundMaxX = 940.0;
  double strikeU = 0.0;        // 0..1 фаза удара
  double strikeArc = 0.0;      // 0..1 дуга взмаха
  int comboIndex = 0;          // 0 косой удар, 1 апперкот, 2 слэм
  double comboQueue = 0.0;     // очередь следующего удара комбо, с
  double dashU = 0.0;          // 0..1 фаза рывка
  double lungeVel = 0.0;       // выпад вперёд по земле, ед/с
  double knockU = 0.0;         // 0..1 фаза отбрасывания для позы
  double knockTotal = 0.0;     // оценка полной длительности отбрасывания
  double moveSpeed = 190.0;    // скорость бега (копия runSpeed для сцены)
  float homeX = 140.0f;         // домашняя точка стойки (лицом вправо)
  double groundY = 0.0;        // плоскость земли для посадки стоп
  double returnT = 0.0;        // время плавного возврата домой, с
  double returnFromX = 0.0;    // x, откуда начался возврат
  bool returning = false;      // идёт возврат в домашнюю стойку
  bool homeGlide = true;       // выключается при покадровом аудите поз
  bool strikeHit = false;      // кадр попадания (сбрасывает сцена)
  bool stepL = false;          // кадр постановки левой ступни
  bool stepR = false;          // кадр постановки правой ступни
  bool plantedL = false;
  bool plantedR = false;
  bool hitFired = false;
  double settledT = 0.0;       // время затухания после отбрасывания
  double hitJolt = 0.0;        // микро-отдача кисти при попадании, с (0.04)
  double slashEmit = 0.0;      // счётчик искр гребня взмаха (0..24)
  Vec2 arcPrevHand{0.0, 0.0};  // прошлая точка кисти для ленты взмаха
  bool arcPrevValid = false;

  // Суставы в мировых единицах (после масштаба и поворота).
  Vec2 pelvis, chest, neck, head, headTip;
  Vec2 shoulderL, shoulderR, elbowL, elbowR, handL, handR;
  Vec2 hipL, hipR, kneeL, kneeR, ankleL, ankleR, footL, footR;
  Vec2 tail[kTailSegs];
  Bone bones[kBoneCount];

  void reset(Vec2 startPos);
  void setState(int s);
  void applyKnockback(Vec2 dir, double force);
  // Комбо: если удар уже идёт, следующий встанет в очередь.
  void requestStrike();
  // Рывок: низкий бросок вперёд с выпадом.
  void startDash();
  // Гребень взмаха: искры-энергия вдоль дуги клинка в окне 0.22..0.38.
  void emitSlashArc(AtomWorld& world);
  void update(double dt, const Wind& wind, double time);
  void buildAtoms(AtomWorld& world, Rng& rng);
  // Возврат домой за 0.28 с: easeOutCubic, обе стопы на groundY.
  void stepHomeReturn(double dt) {
    if (!returning || !homeGlide) return;
    returnT += dt;
    double t = clampd(returnT / kReturnDur, 0.0, 1.0);
    pos.x = lerpd(returnFromX, homeX, easeOutCubic(t));
    pos.y = groundY;
    if (t >= 1.0) { pos.x = homeX; returning = false; }
  }
};

}  // namespace phys // end
