// actor_shade.cpp — расчёт света фигуры и рисование прямоугольников с фаской.
#include "actor_shade.hpp"

#include <cmath>

#include "palette.hpp"
#include "sky.hpp"

namespace rnd {

using core::Vec2;
using gfx::Col;

namespace {

constexpr float kDefaultLamp = 46.f;

// Ближайший верстак в радиусе лампы: даёт warmGlow и warmDir (к лампе).
void findLamp(const core::GameSession& ses, float night, float& glow,
              Vec2& warmDir) {
  glow = 0.f;
  warmDir = Vec2{0.f, 1.f};
  float bestD = -1.f;
  float bestR = kDefaultLamp * 1.15f;
  Vec2 bestPos{0.f, 0.f};
  for (const auto& e : ses.world.entities) {
    if (e.type != core::ObjType::WORKBENCH) continue;
    const core::ObjDef* def = ses.reg.object("workbench");
    float lampR = (def && def->lampRadius > 0.f) ? def->lampRadius
                                                : kDefaultLamp;
    float maxR = lampR * 1.15f;
    float d = core::dist(e.pos, ses.player.pos);
    if (d >= maxR) continue;
    if (bestD < 0.f || d < bestD) {
      bestD = d;
      bestR = maxR;
      bestPos = e.pos;
    }
  }
  if (bestD < 0.f) return;
  float k = 1.f - bestD / (bestR > 1e-4f ? bestR : 1.f);
  glow = core::clampf(k * night, 0.f, 1.f);
  Vec2 toLamp = core::norm(bestPos - ses.player.pos);
  if (core::len(toLamp) > 1e-4f) warmDir = toLamp;
}

}  // namespace

ActorLight computeActorLight(const DrawCtx& c) {
  ActorLight lt;
  if (!c.ses) return lt;
  LightState ls = lightAtHour(c.ses->hourOfDay());
  Vec2 d{ls.sunDir.x, -ls.sunDir.y};
  if (core::len(d) > 1e-4f) lt.keyDir = core::norm(d);
  lt.keyStrength = 0.45f + 0.55f * (1.f - ls.night * 0.65f);
  if (ls.night > 0.03f) findLamp(*c.ses, ls.night, lt.warmGlow, lt.warmDir);
  return lt;
}

void shadedRect(int x, int y, int w, int h, Col base, Col hi, Col sh,
                const ActorLight& lt) {
  if (w <= 0 || h <= 0) return;
  gfx::rect(x, y, w, h, base);
  int kx = lt.keyDir.x >= 0.f ? 1 : -1;
  int ky = lt.keyDir.y >= 0.f ? 1 : -1;
  float k = 0.35f + 0.65f * core::clampf(lt.keyStrength, 0.f, 1.f);
  Col hiC = gfx::fade(hi, k);
  Col shC = gfx::fade(sh, k);
  if (ky <= 0) gfx::rect(x, y, w, 1, hiC);
  else gfx::rect(x, y + h - 1, w, 1, hiC);
  if (kx > 0) gfx::rect(x, y, 1, h, hiC);
  else gfx::rect(x + w - 1, y, 1, h, hiC);
  if (ky <= 0) gfx::rect(x, y + h - 1, w, 1, shC);
  else gfx::rect(x, y, w, 1, shC);
  if (kx > 0) gfx::rect(x + w - 1, y, 1, h, shC);
  else gfx::rect(x, y, 1, h, shC);
  if (lt.warmGlow > 0.12f) {
    Col rim = gfx::fade(pal::kLampWarm, 0.45f * lt.warmGlow);
    int wx = lt.warmDir.x >= 0.f ? 1 : -1;
    int wy = lt.warmDir.y >= 0.f ? 1 : -1;
    if (wy > 0) gfx::rect(x, y + h - 1, w, 1, rim);
    else gfx::rect(x, y, w, 1, rim);
    if (wx > 0) gfx::rect(x + w - 1, y, 1, h, rim);
    else gfx::rect(x, y, 1, h, rim);
  }
}

}  // namespace rnd end
