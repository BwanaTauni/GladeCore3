// sandbox_scene.cpp — шаг общей сцены: ветер и порыв, скелет и атомы героя,
// комбо из трёх ударов и рывок с выпадом, попадания по дереву и монстру,
// заморозка-hitstop с нагревом атомов, тряска и мягкое слежение камеры.
#include "sandbox_scene.hpp"

#include <cmath>

#include "humanoid_body.hpp"

namespace phys {

namespace {

constexpr double kHeroX = 140.0;
constexpr double kTreeX = 330.0;
constexpr double kMonsterX = 470.0;
constexpr double kHeroBack = 30.0;
constexpr double kHeroFar = 560.0;
constexpr double kStopGap = 68.0;      // герой не входит в тушу монстра
constexpr double kHitstop = 0.055;     // заморозка тяжёлого попадания, с
constexpr double kShakeDecay = 5.5;

double smooth01(double t) {
  t = clampd(t, 0.0, 1.0);
  return t * t * (3.0 - 2.0 * t);
}

// Нагрев атомов вокруг точки удара во время заморозки.
void heatAtoms(std::vector<Atom>& list, Vec2 at, double radius) {
  for (Atom& a : list) {
    if (!a.active && a.alpha <= 0.0) continue;
    if (len(a.pos - at) < radius) a.heat = std::max(a.heat, 1.0);
  }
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
  hitstopTimer = 0.0;
  cameraShake = 0.0;
  camX = kHeroX + 30.0;
  dashHitDone = false;
  dashTreeDone = false;
  wind.vec = Vec2{16.0, 0.0};
  wind.gust = 0.0;
  hero.scale = clampd(heroScale, 0.35, 1.15);
  hero.reset(Vec2{kHeroX, 0.0});
  hero.boundMinX = kHeroBack;
  hero.boundMaxX = kHeroFar;
  hero.runMinX = 60.0;
  hero.runMaxX = kMonsterX - kStopGap * hero.scale;
  rebuildHeroAtoms();
  Rng grassRng(31ull);
  grass.build(grassRng, 16.0, 620.0, 0.0, 1.0);
  tree.reset(Vec2{kTreeX, 0.0}, 1.0, 4242ull);
  monster.reset(Vec2{kMonsterX, 0.0}, 1.0, 9090ull);
}

void SandboxScene::setHeroScale(double s) {
  s = clampd(s, 0.35, 1.15);
  if (std::fabs(s - hero.scale) < 1e-6) return;
  hero.scale = s;
  hero.runMaxX = kMonsterX - kStopGap * s;
  rebuildHeroAtoms();
}

void SandboxScene::setMode(int state) {
  if (state == RIG_IDLE || state == RIG_RUN) hero.setState(state);
  if (state == RIG_STRIKE) comboStrike();
}

void SandboxScene::comboStrike() {
  if (hero.state == RIG_KNOCKBACK) return;
  hero.requestStrike();
}

void SandboxScene::dash() {
  if (hero.state == RIG_KNOCKBACK) return;
  dashHitDone = false;
  dashTreeDone = false;
  hero.face = 1.0;
  hero.startDash();
}

void SandboxScene::knockback() {
  hero.applyKnockback(Vec2{1.0, -0.35}, 400.0);
  Vec2 c = hero.pelvis + Vec2{0.0, 30.0 * hero.scale};
  atoms.applyBlastImpulse(c, 260.0 * hero.scale, Vec2{1.0, -0.45}, 380.0);
  triggerHitstop(kHitstop, 0.8, c, 150.0 * hero.scale);
}

void SandboxScene::gust() {
  gustT = 1.0;
  tree.applyGust(Vec2{1.0, 0.0}, 520.0);
}

void SandboxScene::hitMonster() {
  Vec2 at = monster.mesh.nodes[AtomicMonster::N_CHEST].pos;
  Vec2 dir = norm(Vec2{monster.face, -0.35});
  monster.applyHit(at, dir, 640.0);
  cameraShake = std::max(cameraShake, 0.55);
}

void SandboxScene::triggerHitstop(double seconds, double shake, Vec2 at,
                                  double radius) {
  hitstopTimer = std::max(hitstopTimer, seconds);
  cameraShake = std::max(cameraShake, shake);
  impactPoint = at;
  impactRadius = radius;
}

void SandboxScene::spikeHeat() {
  heatAtoms(atoms.atoms, impactPoint, impactRadius);
  heatAtoms(monster.mesh.atoms, impactPoint, impactRadius * 0.8);
  heatAtoms(monster.mesh.aura, impactPoint, impactRadius * 0.8);
}

void SandboxScene::updateWind(double dt) {
  gustT = clampd(gustT - dt * 1.15, 0.0, 1.0);
  double g = smooth01(gustT);
  double base = 16.0 + 10.0 * std::sin(time * 0.7) + 6.0 * std::sin(time * 1.3);
  wind.vec = Vec2{base + g * 150.0, 0.0};
  wind.gust = g;
}

void SandboxScene::updateCamera(double dt) {
  cameraShake = std::max(0.0, cameraShake - dt * kShakeDecay);
  double target = clampd(hero.pos.x + 60.0, 200.0, 330.0);
  camX += (target - camX) * (1.0 - std::exp(-3.2 * dt));
}

void SandboxScene::handleSteps() {
  double r = 34.0 * hero.scale;
  if (hero.stepL) grass.crushAt(hero.footL.x, r, hero.face, 0.95);
  if (hero.stepR) grass.crushAt(hero.footR.x, r, hero.face, 0.95);
}

// Рывок телом: герой врезается в дерево или монстра и сбивает плоть.
void SandboxScene::handleDashContact() {
  if (hero.state != RIG_DASH) return;
  double s = hero.scale;
  if (!dashTreeDone && std::fabs(hero.pos.x + hero.face * 24.0 * s -
                                 tree.base.x) < 34.0 * s) {
    dashTreeDone = true;
    Vec2 at = Vec2{tree.base.x, -tree.trunkH * 0.55 * tree.scale};
    tree.applyHit(at, Vec2{hero.face, -0.22}, 420.0);
    grass.blast(at, 110.0, Vec2{hero.face, -0.2}, 240.0);
    triggerHitstop(kHitstop * 0.75, 0.55, at, 90.0 * s);
  }
  if (dashHitDone) return;
  if (hero.pos.x > monster.pos.x) return;
  if (std::fabs(hero.pos.x - monster.pos.x) > kStopGap * s + 14.0) return;
  dashHitDone = true;
  Vec2 chest = monster.mesh.nodes[AtomicMonster::N_CHEST].pos;
  Vec2 dir = norm(Vec2{hero.face, -0.22});
  Vec2 at = Vec2{chest.x - 10.0, chest.y + 40.0};
  monster.applyHit(at, dir, 460.0);
  grass.blast(at, 130.0, dir, 260.0);
  triggerHitstop(kHitstop, 0.7, at, 110.0 * s);
}

// Попадание удара: искры и трава всегда; дерево и монстр — если достал.
void SandboxScene::handleStrike() {
  if (!hero.strikeHit) return;
  double s = hero.scale;
  int step = hero.comboIndex;
  Vec2 dir = step == 1 ? norm(Vec2{hero.face * 0.55, -0.85})
                       : norm(Vec2{hero.face * 1.0, step == 2 ? 0.75 : 0.42});
  Vec2 c = hero.handR + dir * (26.0 * s);
  double force = step == 0 ? 24.0 : (step == 1 ? 30.0 : 40.0);
  atoms.applyBlastImpulse(c, (110.0 + 10.0 * step) * s, dir, force);
  grass.blast(c, (150.0 + 15.0 * step) * s, dir, 320.0 + 40.0 * step);
  bool heavy = false;
  if (std::fabs(c.x - tree.base.x) < 48.0 * s && c.y > -tree.trunkH * s) {
    tree.applyHit(c, dir, 380.0 + 80.0 * step);
    heavy = true;
  }
  Vec2 mchest = monster.mesh.nodes[AtomicMonster::N_CHEST].pos;
  double md = len(c - mchest);
  if (md < 96.0 * s || std::fabs(c.x - monster.pos.x) < 52.0 * s) {
    monster.applyHit(c, dir, 420.0 + 90.0 * step);
    heavy = true;
  }
  if (heavy) {
    triggerHitstop(kHitstop, 0.75 + 0.1 * step, c, 95.0 * s);
  } else {
    cameraShake = std::max(cameraShake, 0.25);
  }
}

void SandboxScene::step(double dt) {
  dt = clampd(dt, 0.0001, 0.05);
  if (hitstopTimer > 0.0) {  // заморозка удара: мир стоит, атомы пылают
    hitstopTimer = std::max(0.0, hitstopTimer - dt);
    spikeHeat();
    cameraShake = std::max(0.0, cameraShake - dt * kShakeDecay * 0.5);
    return;
  }
  time += dt;
  updateWind(dt);
  updateCamera(dt);
  hero.update(dt, wind, time);
  hero.emitSlashArc(atoms);
  if (hero.state != RIG_KNOCKBACK)
    hero.pos.x = std::min(hero.pos.x, monster.pos.x - kStopGap * hero.scale);
  handleSteps();
  handleDashContact();
  handleStrike();
  atoms.groundY = groundY;
  atoms.step(dt, hero.bones, HumanoidRig::kBoneCount, wind, time);
  grass.step(dt, wind, time);
  tree.step(dt, wind, time);
  monster.step(dt, wind, time);
}

}  // namespace phys // end
