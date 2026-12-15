// fx_bindings.cpp — событие -> частицы/качание/тряска по карте из раздела 4.7.
#include "fx_bindings.hpp"

#include <cmath>

namespace phys {

using core::Ev;
using core::Vec2;

namespace {

Vec2 rndDir(core::Rng& r, float speedLo, float speedHi) {
  float a = r.rangeF(0.f, 6.2831853f);
  float sp = r.rangeF(speedLo, speedHi);
  return Vec2{std::cos(a) * sp, std::sin(a) * sp};
}

void emitLeaves(FxSystems& fx, Vec2 at, int n, core::Rng& rng) {
  for (int i = 0; i < n; ++i) {
    Vec2 p{at.x + rng.rangeF(-16.f, 16.f), at.y - rng.rangeF(18.f, 34.f)};
    Vec2 v = rndDir(rng, 8.f, 26.f);
    fx.particles.emit(PType::LEAF, p, v, rng.rangeF(2.5f, 4.f), 2.f,
                      static_cast<uint8_t>(rng.range(0, 1)), at.y + 6.f);
  }
}

void emitChips(FxSystems& fx, Vec2 at, int n, core::Rng& rng) {
  for (int i = 0; i < n; ++i) {
    Vec2 p{at.x + rng.rangeF(-3.f, 3.f), at.y - rng.rangeF(6.f, 14.f)};
    Vec2 v = rndDir(rng, 40.f, 120.f);
    v.y -= 60.f;
    fx.particles.emit(PType::CHIP, p, v, 1.2f, 1.f,
                      static_cast<uint8_t>(rng.range(0, 2)), at.y + 4.f);
  }
}

void emitDust(FxSystems& fx, Vec2 at, int n, core::Rng& rng, float spread) {
  for (int i = 0; i < n; ++i) {
    Vec2 p{at.x + rng.rangeF(-spread, spread), at.y + rng.rangeF(-2.f, 2.f)};
    Vec2 v{rng.rangeF(-14.f, 14.f), rng.rangeF(-26.f, -8.f)};
    fx.particles.emit(PType::DUST, p, v, 0.6f, rng.rangeF(1.f, 3.f), 2,
                      at.y + 6.f);
  }
}

void emitSparks(FxSystems& fx, Vec2 at, int n, core::Rng& rng) {
  for (int i = 0; i < n; ++i) {
    Vec2 p{at.x + rng.rangeF(-4.f, 4.f), at.y + rng.rangeF(-8.f, 0.f)};
    Vec2 v = rndDir(rng, 20.f, 70.f);
    fx.particles.emit(PType::SPARK, p, v, 0.25f, 2.f, 0, at.y + 6.f);
  }
}

// Синхронизация облака атомов: пересборка при смене снаряжения и первом шаге.
void syncActorAtoms(FxSystems& fx, const core::Equipment& eq) {
  const ActorRig& r = fx.actor;
  const core::ItemDef* tool = nullptr;
  (void)tool;
  bool armor = !eq.slots[core::EQ_CHEST].empty();
  bool helmet = !eq.slots[core::EQ_HEAD].empty();
  bool axe = eq.toolInHands() == "wooden_axe";
  std::uint8_t g = static_cast<std::uint8_t>((armor ? 1 : 0) |
                                             (helmet ? 2 : 0) |
                                             (axe ? 4 : 0));
  if (!fx.atoms.init || fx.atoms.gear != g)
    fx.atoms.rebuild(r, armor, helmet, axe);
}

}  // namespace

void onEvents(const core::EventQueue& q, const core::World& world,
              FxSystems& fx) {
  fx.fxSeed = fx.fxSeed * 6364136223846793005ull + 1442695040888963407ull;
  core::Rng rng(fx.fxSeed ^ (static_cast<std::uint64_t>(q.count) * 7919ull));
  for (int i = 0; i < q.count; ++i) {
    const core::EvRec& r = q.at(i);
    Vec2 at{r.x, r.y};
    switch (r.type) {
      case Ev::CHOP_HIT:
        emitLeaves(fx, at, 5, rng);
        emitChips(fx, at, 5, rng);
        emitDust(fx, at, 2, rng, 3.f);
        fx.sway.impulse(r.id, 1.f, 0.35f);
        fx.actor.applyHitRecoil(core::norm(at - fx.actor.pos), 1.0f);
        fx.atoms.shatterImpulse(at, core::norm(fx.actor.pos - at), 55.0f);
        break;
      case Ev::TREE_FALL_START:
        fx.sway.impulse(r.id, 1.f, 0.5f);
        emitLeaves(fx, at, 10, rng);
        break;
      case Ev::TREE_LAND:
        emitLeaves(fx, at, 18, rng);
        emitDust(fx, at, 8, rng, 8.f);
        fx.shake = 1.5f;
        fx.shakeT = 0.2f;
        fx.crush.push_back(CrushSource{at, 60.f, 1.f});
        break;
      case Ev::DROP_SPAWN:
        emitDust(fx, at, 2, rng, 2.f);
        break;
      case Ev::PICKUP:
        emitSparks(fx, at, 3, rng);
        break;
      case Ev::PLACE_OK:
        emitDust(fx, at, 6, rng, 7.f);
        break;
      case Ev::CRAFT_OK:
        emitSparks(fx, at + Vec2{0.f, -10.f}, 6, rng);
        break;
      default:
        break;
    }
    (void)world;
  }
}

void stepActorFx(FxSystems& fx, const core::Player& pl, Vec2 aimWorld,
                 float dt, const core::Equipment& eq) {
  if (!fx.actor.init) fx.actor.reset(pl.pos);
  fx.actor.update(dt, pl, aimWorld, fx.wind);
  const ActorRig& r = fx.actor;
  syncActorAtoms(fx, eq);
  fx.atoms.update(dt, r, fx.wind, fx.time, pl.swinging);
  fx.crush.push_back(CrushSource{r.footL, 3.8f, r.plantedL ? 0.90f : 0.25f});
  fx.crush.push_back(CrushSource{r.footR, 3.8f, r.plantedR ? 0.90f : 0.25f});
}

void spawnAmbient(FxSystems& fx, float hour, float dt, Vec2 around) {
  bool night = hour >= 19.5f || hour < 5.f;
  if (!night) return;
  core::Rng rng(fx.fxSeed + static_cast<std::uint64_t>(fx.time * 1000.f) *
                                 31ull + 977ull);
  int want = 12 + static_cast<int>(12.f * core::clampf(
                                       (fx.time - std::floor(fx.time * 0.1f) *
                                                       10.f) /
                                       10.f, 0.f, 1.f));
  int have = fx.particles.countOf(PType::FIREFLY);
  if (have >= want) return;
  int add = want - have;
  if (rng.f01() > dt * 3.2f * static_cast<float>(add)) return;
  Vec2 p{around.x + rng.rangeF(-180.f, 180.f), around.y + rng.rangeF(-110.f, 110.f)};
  Vec2 v{rng.rangeF(-8.f, 8.f), rng.rangeF(-8.f, 8.f)};
  fx.particles.emit(PType::FIREFLY, p, v, rng.rangeF(6.f, 10.f), 2.f,
                    static_cast<uint8_t>(rng.range(0, 255)), p.y + 400.f);
}

}  // namespace phys end
