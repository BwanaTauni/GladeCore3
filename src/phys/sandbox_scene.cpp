// sandbox_scene.cpp — шаг общей сцены: ветер и порыв, скелет и атомы героя,
// шаги по траве, попадание удара по дереву и монстру, кувырк и отбрасывание.
#include "sandbox_scene.hpp"

#include <cmath>

#include "humanoid_body.hpp"

namespace phys {

namespace {

constexpr double kHeroX = 200.0;
constexpr double kTreeX = 600.0;
constexpr double kMonsterX = 800.0;

double smooth01(double t) {
  t = clampd(t, 0.0, 1.0);
  return t * t * (3.0 - 2.0 * t);
}

}  // namespace

SandboxScene::SandboxScene() : atoms(777ull) { reset(1.0); }

void SandboxScene::rebuildHeroAtoms() {
  atoms.reset(777ull);
  Rng rng(99ull);
  buildHumanoidAtoms(atoms, hero, rng);
  atoms.snapToBones(hero.bones, HumanoidRig::kBoneCount);
}

void SandboxScene::reset(double heroScale) {
  time = 0.0;
  gustT = 0.0;
  wind.vec = Vec2{16.0, 0.0};
  wind.gust = 0.0;
  hero.scale = clampd(heroScale, 0.35, 1.15);
  hero.reset(Vec2{kHeroX, 0.0});
  hero.runMinX = 60.0;
  hero.runMaxX = 330.0 + 120.0 * hero.scale;
  rebuildHeroAtoms();
  Rng grassRng(31ull);
  grass.build(grassRng, 20.0, 990.0, 0.0, 1.0);
  tree.reset(Vec2{kTreeX, 0.0}, 1.0, 4242ull);
  monster.reset(Vec2{kMonsterX, 0.0}, 1.0, 9090ull);
}

void SandboxScene::setHeroScale(double s) {
  s = clampd(s, 0.35, 1.15);
  if (std::fabs(s - hero.scale) < 1e-6) return;
  hero.scale = s;
  hero.runMaxX = 330.0 + 120.0 * s;
  rebuildHeroAtoms();
}

void SandboxScene::setMode(int state) {
  if (state == RIG_IDLE || state == RIG_RUN || state == RIG_STRIKE)
    hero.setState(state);
}

void SandboxScene::knockback() {
  hero.applyKnockback(Vec2{1.0, -0.35}, 400.0);
  Vec2 c = hero.pelvis + Vec2{0.0, 30.0 * hero.scale};
  atoms.applyBlastImpulse(c, 260.0 * hero.scale, Vec2{1.0, -0.45}, 380.0);
}

void SandboxScene::gust() {
  gustT = 1.0;
  tree.applyGust(Vec2{1.0, 0.0}, 520.0);
}

void SandboxScene::hitMonster() {
  Vec2 at = monster.mesh.nodes[AtomicMonster::N_CHEST].pos;
  Vec2 dir = norm(Vec2{monster.face, -0.35});
  monster.applyHit(at, dir, 640.0);
}

void SandboxScene::updateWind(double dt) {
  gustT = clampd(gustT - dt * 1.15, 0.0, 1.0);
  double g = smooth01(gustT);
  double base = 16.0 + 10.0 * std::sin(time * 0.7) + 6.0 * std::sin(time * 1.3);
  wind.vec = Vec2{base + g * 150.0, 0.0};
  wind.gust = g;
}

void SandboxScene::handleSteps() {
  double r = 34.0 * hero.scale;
  if (hero.stepL) grass.crushAt(hero.footL.x, r, hero.face, 0.95);
  if (hero.stepR) grass.crushAt(hero.footR.x, r, hero.face, 0.95);
}

// Попадание удара: искры и трава всегда, дерево и монстр — если достал.
void SandboxScene::handleStrike() {
  if (!hero.strikeHit) return;
  double s = hero.scale;
  Vec2 dir = norm(Vec2{hero.face * 1.0, 0.42});
  Vec2 c = hero.handR + dir * (26.0 * s);
  atoms.applyBlastImpulse(c, 110.0 * s, dir, 24.0);
  grass.blast(c, 170.0 * s, dir, 320.0);
  double treeDist = std::fabs(c.x - tree.base.x);
  if (treeDist < 150.0 * s) tree.applyHit(c, dir, 420.0);
  Vec2 mchest = monster.mesh.nodes[AtomicMonster::N_CHEST].pos;
  if (len(c - mchest) < 230.0 * s || std::fabs(c.x - monster.pos.x) < 140.0 * s)
    monster.applyHit(c, dir, 520.0);
}

void SandboxScene::step(double dt) {
  dt = clampd(dt, 0.0001, 0.05);
  time += dt;
  updateWind(dt);
  hero.update(dt, wind, time);
  handleSteps();
  handleStrike();
  atoms.groundY = groundY;
  atoms.step(dt, hero.bones, HumanoidRig::kBoneCount, wind, time);
  grass.step(dt, wind, time);
  tree.step(dt, wind, time);
  monster.step(dt, wind, time);
}

}  // namespace phys // end
