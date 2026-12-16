#pragma once
// actor_atoms_fill.hpp — внутренний контракт сборки облака: геометрия ролей
// (капюшон, мантия, броня, конечности, плащ, топор, дым) и якорь кости.
#include "actor_atoms.hpp"

namespace phys {

// Якорь кости в логических px мира (середина звена, сустав или точка плаща).
core::Vec2 anchorOf(const ActorRig& r, std::uint8_t bone);
// Заполнить облако атомами по текущему скелету и снаряжению.
void fillCloud(ActorAtomCloud& c, const ActorRig& rig, bool hasArmor,
               bool hasHelmet, bool hasAxe);

}  // namespace phys // end
