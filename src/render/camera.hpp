#pragma once
// camera.hpp — камера 3/4: следит за игроком, дрожит при событиях, держит мир.
#include "../core/math2d.hpp"

namespace rnd {

struct Camera3Q {
  core::Vec2 pos{700.f, 450.f};
  float halfW = 320.f;
  float halfH = 180.f;
  core::Vec2 shake{0.f, 0.f};
  float shakeT = 0.f;
  float shakeAmp = 0.f;

  void snapTo(core::Vec2 target, float worldW, float worldH);
  void update(float dt, core::Vec2 target, float followS, float offsetUp,
              float worldW, float worldH);
  void addShake(float amp, float dur);
  core::Vec2 toScreen(core::Vec2 w) const;
  core::Vec2 toWorld(core::Vec2 s) const;
  void clampToWorld(float worldW, float worldH);
};

}  // namespace rnd // end
