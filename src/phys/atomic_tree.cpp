// atomic_tree.cpp — ствол-цепочка с пружиной наклона и изгиба, крона из 160
// листовых атомов, сброс и полёт опавших листьев до земли.
#include "atomic_tree.hpp"

#include <cmath>

namespace phys {

namespace {

constexpr double kLeanSpring = 34.0;
constexpr double kLeanDamp = 3.4;
constexpr double kBendSpring = 22.0;
constexpr double kBendDamp = 2.6;
constexpr double kGravity = 420.0;
constexpr double kLeafDrag = 1.4;
constexpr double kShedChance = 1.15;  // вероятность сброса листа в секунду

}  // namespace

Vec2 AtomicTree::crown() const {
  double s = scale;
  return base + Vec2{std::sin(lean) * trunkH * s, -std::cos(lean) * trunkH * s};
}

void AtomicTree::reset(Vec2 pos, double treeScale, std::uint64_t seed) {
  base = pos;
  scale = treeScale;
  rng = Rng(seed);
  lean = 0.0;
  leanVel = 0.0;
  bend = 0.0;
  bendVel = 0.0;
  sway = rng.f01() * kTau;
  hitFlash = 0.0;
  leafCount = 0;
  for (ShedLeaf& s : shed) s.active = false;
  for (int i = 0; i < kTrunkNodes; ++i) {
    double t = static_cast<double>(i) / static_cast<double>(kTrunkNodes - 1);
    node[i] = base + Vec2{0.0, -trunkH * scale * t};
  }
  buildLeaves();
}

// Крона: эллипс листовых атомов над верхушкой; пружина к узлу кроны.
void AtomicTree::buildLeaves() {
  leaves.clear();
  leafCount = 0;
  Vec2 top = crown();
  leafBone = Bone{top, 0.0};
  double rx = 62.0 * scale, ry = 44.0 * scale;
  for (int i = 0; i < kLeafAtoms; ++i) {
    Atom a;
    a.mat = matLeaf;
    a.boneId = 0;
    double ang = rng.f01() * kTau;
    double r = std::sqrt(rng.f01());
    Vec2 off{std::cos(ang) * r * rx, std::sin(ang) * r * ry - 18.0 * scale};
    a.anchorOffset = off;
    a.pos = top + off;
    a.vel = Vec2{0.0, 0.0};
    a.phase = rng.f01() * kTau;
    a.baseSize = rng.range(matLeaf.minSize, matLeaf.maxSize) * scale;
    a.size = a.baseSize;
    a.baseAlpha = rng.range(matLeaf.minAlpha, matLeaf.maxAlpha);
    a.alpha = a.baseAlpha;
    a.active = true;
    leaves.push_back(a);
    ++leafCount;
  }
}

void AtomicTree::applyHit(Vec2 hitPoint, Vec2 dir, double force) {
  Vec2 d = norm(dir);
  double arm = clampd(len(hitPoint - base) / (trunkH * scale + 1.0), 0.2, 1.2);
  leanVel += d.x * force * 0.010 * arm;
  bendVel += d.x * force * 0.006 * arm;
  hitFlash = 1.0;
  int drop = static_cast<int>(clampd(force * 0.02, 2.0, 16.0));
  for (int k = 0; k < drop; ++k) {
    for (ShedLeaf& s : shed) {
      if (s.active) continue;
      double ang = rng.f01() * kTau;
      s.pos = crown() + Vec2{std::cos(ang) * 52.0 * scale,
                             std::sin(ang) * 30.0 * scale};
      s.vel = Vec2{d.x * force * 0.20 + rng.range(-26.0, 26.0),
                   rng.range(-90.0, -30.0)};
      s.size = rng.range(matLeaf.minSize, matLeaf.maxSize) * scale;
      s.alpha = rng.range(0.6, 0.95);
      s.age = 0.0;
      s.life = rng.range(1.8, 3.4);
      s.phase = rng.f01() * kTau;
      s.active = true;
      break;
    }
  }
}

void AtomicTree::applyGust(Vec2 dir, double force) {
  Vec2 d = norm(dir);
  leanVel += d.x * force * 0.0028;
  bendVel += d.x * force * 0.0042;
}

// Опавший лист: ветер, тяжесть, покачивание; на земле тает и гаснет.
void AtomicTree::stepShed(double dt, const Wind& wind) {
  for (ShedLeaf& s : shed) {
    if (!s.active) continue;
    s.age += dt;
    s.vel.x += wind.vec.x * (0.9 * dt);
    s.vel.y += (kGravity - s.vel.y * kLeafDrag) * dt;
    s.vel.x += std::sin(s.age * 6.5 + s.phase) * 30.0 * dt;
    s.pos = s.pos + s.vel * dt;
    if (s.pos.y >= 0.0) {
      s.pos.y = 0.0;
      s.vel = Vec2{0.0, 0.0};
      s.alpha -= dt * 0.85;
    }
    if (s.age >= s.life || s.alpha <= 0.02) s.active = false;
  }
}

// Сбросить один лист из кроны (если есть свободный слот).
void AtomicTree::shedOne(double windX) {
  for (ShedLeaf& s : shed) {
    if (s.active) continue;
    s.pos = crown() + Vec2{rng.range(-1.0, 1.0) * 52.0 * scale,
                           rng.range(-1.0, 1.0) * 28.0 * scale};
    s.vel = Vec2{windX * 0.5 + rng.range(-16.0, 16.0),
                 rng.range(-40.0, -8.0)};
    s.size = rng.range(matLeaf.minSize, matLeaf.maxSize) * scale;
    s.alpha = rng.range(0.6, 0.95);
    s.age = 0.0;
    s.life = rng.range(1.6, 3.0);
    s.phase = rng.f01() * kTau;
    s.active = true;
    return;
  }
}

// Крона: листья догоняют узел кроны с пружиной, ветром и вихрями.
void AtomicTree::stepLeaves(double dt, const Wind& wind, double time) {
  double gustK = 1.0 + 3.0 * wind.gust;
  for (Atom& a : leaves) {
    Vec2 target = leafBone.pos + rotate(a.anchorOffset, leafBone.angle);
    Vec2 acc = (target - a.pos) * a.mat.stiffness - a.vel * a.mat.damping;
    acc = acc + wind.vec * (a.mat.windSensitivity * 0.9 * gustK);
    Vec2 c = curl2(a.pos.x * 0.02, a.pos.y * 0.02 + time * 0.13, 0x7A11u);
    acc = acc + c * (a.mat.turbulence * 32.0);
    a.vel = a.vel + acc * dt;
    a.pos = a.pos + a.vel * dt;
  }
  double p = kShedChance * gustK * dt;
  if (rng.f01() < p) shedOne(wind.vec.x);
  if (rng.f01() < p * 0.5) shedOne(wind.vec.x);
}

void AtomicTree::step(double dt, const Wind& wind, double time) {
  dt = clampd(dt, 0.0001, 0.05);
  double s = scale;
  // Ветер и порыв гнут ствол; колыхание кроны — отдельная волна.
  double leanTarget = clampd(wind.vec.x * (0.0018 * (1.0 + 2.2 * wind.gust)),
                             -0.34, 0.34);
  double accL = (leanTarget - lean) * kLeanSpring - leanVel * kLeanDamp;
  leanVel += accL * dt;
  lean += leanVel * dt;
  lean = clampd(lean, -0.42, 0.42);
  double bendT = std::sin(time * 2.1 + sway) * 0.05 * (1.0 + wind.gust);
  double accB = (bendT - bend) * kBendSpring - bendVel * kBendDamp;
  bendVel += accB * dt;
  bend += bendVel * dt;
  // Узлы ствола: наклон растёт к верхушке, изгиб добавляется вверху.
  for (int i = 0; i < kTrunkNodes; ++i) {
    double t = static_cast<double>(i) / static_cast<double>(kTrunkNodes - 1);
    double ang = lean * (0.35 + 0.65 * t) + bend * t * t;
    double len = trunkH * s * t;
    node[i] = base + Vec2{std::sin(ang) * len, -std::cos(ang) * len};
  }
  Vec2 top = node[kTrunkNodes - 1];
  leafBone.pos = top;
  leafBone.angle = lean * 0.8 + bend;
  stepLeaves(dt, wind, time);
  stepShed(dt, wind);
  hitFlash -= dt * 2.6;
  if (hitFlash < 0.0) hitFlash = 0.0;
}

}  // namespace phys // end
