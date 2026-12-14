#pragma once
// chop.hpp — рубка, падение, пенёк, дропы и магнит: вызовы из шага сессии.
#include <string>

#include "events.hpp"
#include "inventory.hpp"
#include "player.hpp"
#include "registry.hpp"
#include "rng.hpp"
#include "tuning.hpp"
#include "world.hpp"

namespace core {

struct DropCtx {
  const Registry* reg = nullptr;
  const Tuning* tun = nullptr;
  Rng* rng = nullptr;
  EventQueue* ev = nullptr;
};

int countDrops(const World& w);
bool spawnDrop(World& w, Vec2 at, const std::string& item, Vec2 vel,
               const DropCtx& c);
void spawnDropBurst(World& w, Vec2 at, const std::string& item, int n,
                    const DropCtx& c);
void applyChopHit(World& w, int targetId, int damage, Vec2 fromPos,
                  const DropCtx& c);
void tickFalling(World& w, float dt, const DropCtx& c);
void tickDrops(World& w, Player& pl, Inventory& inv, float dt,
               const DropCtx& c);

}  // namespace core // end
