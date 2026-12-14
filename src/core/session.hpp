#pragma once
// session.hpp — игровая сессия: мир, игрок, инвентарь, часы, ГПСЧ, события тика.
#include <string>

#include "crafting.hpp"
#include "equipment.hpp"
#include "events.hpp"
#include "inventory.hpp"
#include "player.hpp"
#include "registry.hpp"
#include "rng.hpp"
#include "stats.hpp"
#include "tuning.hpp"
#include "world.hpp"

namespace core {

struct Command {
  float mx = 0.f;
  float my = 0.f;
  bool chopHeld = false;
  bool chopPressed = false;
};

struct GameSession {
  Registry reg;
  Tuning tun;
  World world;
  Player player;
  Inventory inv;
  Equipment equip;
  Rng rng;
  EventQueue events;
  float clock = 0.f;
  int day = 1;
  int tickNo = 0;
  unsigned int seed = 20261215u;
  bool paused = false;

  Status loadData(const std::string& dataDir);
  void newGame(unsigned int sd);
  EventQueue& tick(const Command& cmd);

  Stats stats() const;
  float hourOfDay() const;
  void clockText(char* buf, int n) const;

  Status equipAt(int invIndex, int slot);
  Status unequipSlot(int slot);
  Status craftRecipe(const std::string& recipeId, const std::string& station);
  Status placeAt(const std::string& type, float x, float y);
  int workbenchInAura(Vec2 pos) const;
  int activeDropCount() const;
  void pickHotbar(int idx);

  Status save(const std::string& path);
  Status load(const std::string& path);
};

}  // namespace core // end
