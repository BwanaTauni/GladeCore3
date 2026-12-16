#pragma once
// actor_atoms.hpp — облако атомов героя (до 640): плотное ядро-силуэт, свечение
// глаз и ядра, ткань плаща и атмосферные искры. Размер и прозрачность — у атома.
#include <array>
#include <cstdint>

#include "../core/math2d.hpp"
#include "actor_rig.hpp"
#include "wind.hpp"

namespace phys {

struct BodyAtom {
  core::Vec2 pos{0.f, 0.f};
  core::Vec2 vel{0.f, 0.f};        // скорость в логических px/с мира
  core::Vec2 localOffset{0.f, 0.f};  // якорь: смещение; звено: {доля, бок}
  std::uint8_t boneId = 0;  // 0 таз, 1 грудь, 2 голова, 3/4 плечо L/R,
                            // 5/6 бедро L/R, 7 плащ, 8 топор, 9/10 предплечье L/R,
                            // 11/12 голень L/R, 13/14 сапог L/R, 15/16 кисть L/R
  std::uint8_t matId = 0;   // 0 ткань, 1 броня/дерево, 2 пламя ядра, 3 пламя внешнее,
                            // 4 сталь, 5 искра, 6 тёмный капюшон
  float stiffness = 0.f;    // пружина к кости
  float damping = 0.f;
  float phase = 0.f;
  float heat = 0.f;         // 0..1 жар: свечение и возбуждение
  float link = 0.f;         // плащ: доля ленты 0..6
  float size = 2.f;         // px кадра 1920x1080 (1.0..4.5), умножается на rig.scale
  float alpha = 1.f;        // прозрачность 0.15..1.0
};

struct ActorAtomCloud {
  static const int kMaxAtoms = 640;
  std::array<BodyAtom, kMaxAtoms> atoms;
  int count = 0;
  bool init = false;
  std::uint8_t gear = 0;  // биты: 1 броня, 2 шлем, 4 топор

  // Собрать атомы по скелету (капюшон, мантия, броня, ноги, руки, плащ, дым).
  void rebuild(const ActorRig& rig, bool hasArmor, bool hasHelmet,
               bool hasAxe);
  // Шаг: пружины к костям, вихри, ветер, тяга дыма, жар; замах будит руку и топор.
  void update(float dt, const ActorRig& rig, const Wind& wind, float time,
              bool swinging);
  // Толчок от удара: радиальный разлёт тем сильнее, чем мягче атом.
  void shatterImpulse(core::Vec2 origin, core::Vec2 dir, float force);
};

}  // namespace phys // end
