#pragma once
// humanoid_body.hpp — сборка облака атомов духа (~480 штук): плотный силуэт,
// пламя головы, дымный хвост, искры у кистей. Без одежды и головных уборов.
#include "atom_world.hpp"
#include "humanoid_rig.hpp"

namespace phys {

// Добавить в мир атомы героя по текущему скелету (вызывается после reset).
void buildHumanoidAtoms(AtomWorld& world, const HumanoidRig& rig, Rng& rng);

}  // namespace phys // end
