#pragma once
// actor_atoms.hpp — облако пиксельных атомов героя: кости, пламя головы, шарф.
#include <array>
#include <cstdint>

#include "../core/math2d.hpp"
#include "actor_rig.hpp"
#include "wind.hpp"

namespace phys {

struct BodyAtom {
  core::Vec2 pos{0.f, 0.f};
  core::Vec2 vel{0.f, 0.f};  // скорость относительно корпуса героя
  core::Vec2 localOffset{0.f, 0.f};  // кость: смещение; конец/топор: {вдоль, поперёк}
  std::uint8_t boneId = 0;  // 0 hip, 1 chest, 2 headFlame, 3 armL, 4 armR,
                            // 5 legL, 6 legR, 7 scarf, 8 tool
  std::uint8_t matId = 0;   // 0 cloth, 1 armor/wood, 2 flameCore,
                            // 3 flameOuter, 4 steel, 5 ember
  float stiffness = 0.f;    // пружина к цели на кости
  float damping = 0.f;
  float phase = 0.f;
  float heat = 0.f;         // 0..1 жар: свечение и возбуждение
  float link = 0.f;         // шарф: доля ленты 0..5
};

struct ActorAtomCloud {
  static const int kMaxAtoms = 220;
  std::array<BodyAtom, kMaxAtoms> atoms;
  int count = 0;
  bool init = false;
  std::uint8_t gear = 0;  // биты: 1 броня, 2 шлем, 4 топор

  // Собрать атомы по костям скелета (одежда, шлем и топор — по флагам).
  void rebuild(const ActorRig& rig, bool hasArmor, bool hasHelmet,
               bool hasAxe);
  // Шаг: пружины к костям, вихри, ветер, жар; замах будит руку и топор.
  void update(float dt, const ActorRig& rig, const Wind& wind, float time,
              bool swinging);
  // Толчок от удара: радиальный разлёт тем сильнее, чем мягче атом.
  void shatterImpulse(core::Vec2 origin, core::Vec2 dir, float force);
};

}  // namespace phys // end
