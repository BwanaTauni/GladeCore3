#pragma once
// player.hpp — состояние игрока: позиция, лицо, замах, походка.
#include <string>

#include "math2d.hpp"

namespace core {

struct Player {
  Vec2 pos{640.f, 500.f};
  Vec2 vel{0.f, 0.f};
  Vec2 facing{0.f, -1.f};
  float radius = 5.f;

  float walkPhase = 0.f;
  float moved = 0.f;

  bool swinging = false;
  float swingT = 0.f;      // мс с начала замаха
  float swingDur = 260.f;  // мс длительности замаха
  float swingCd = 0.f;     // мс до следующего замаха
  bool swingApplied = false;
  int swingTargetId = -1;
  float hitFlash = 0.f;
  float breathT = 0.f;

  void reset();
};

struct World;

// Движение за шаг dt: диагональ нормализуется, скольжение по кругам, границы.
void movePlayer(Player& pl, Vec2 wish, float dt, const World& w,
                float moveSpeed);

}  // namespace core // end
