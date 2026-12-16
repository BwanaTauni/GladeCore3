// atom_world.cpp — шаг атомов: пружина Гука к кости, вихри, ветер, тяга,
// упругая земля, круговорот мигающих атомов и ударная волна.
#include "atom_world.hpp"

namespace phys {

namespace {

constexpr std::uint32_t kCurlSeed = 0x51ED270Bu;
constexpr double kCurlScale = 0.018;   // пространственная частота вихрей
constexpr double kCurlAmp = 55.0;      // ускорение вихрей на единицу турбулентности
constexpr double kMaxSpeed = 1600.0;   // предел скорости атома, ед/с
constexpr double kBlastScale = 6.0;    // разлёт: импульс -> скорость (обратно массе)
constexpr double kBounce = 0.34;       // упругость земли
constexpr double kGroundFriction = 0.70;
constexpr double kHeatCool = 0.85;     // остывание жара, 1/с
constexpr double kStunSpring = 0.06;   // доля пружины во время разлёта
constexpr double kStunDamp = 0.35;     // доля демпфера во время разлёта
constexpr double kStunGravity = 320.0; // тяжесть свободного атома, ед/с^2
constexpr double kStunTime = 0.85;     // длительность разлёта, с

// Стартовый жар по роли: пламя и угли тёплые, остальное остывает.
double heatOfRole(std::uint8_t role) {
  if (role == RoleHeadFlame || role == RoleMonsterAura) return 0.95;
  if (role == RoleEnergyTrail) return 0.85;
  return 0.0;
}

int clampBone(int id, int boneCount) {
  if (id < 0) return 0;
  return id >= boneCount ? boneCount - 1 : id;
}

}  // namespace

AtomWorld::AtomWorld(std::uint64_t seed) : rng(seed) {
  atoms.reserve(kCapacity);
}

void AtomWorld::reset(std::uint64_t seed) {
  rng = Rng(seed);
  for (Atom& a : atoms) a.active = false;
  atoms.clear();
}

int AtomWorld::allocSlot() {
  for (int i = 0; i < static_cast<int>(atoms.size()); ++i)
    if (!atoms[static_cast<std::size_t>(i)].active) return i;
  if (static_cast<int>(atoms.size()) >= kCapacity) return -1;
  atoms.emplace_back();
  return static_cast<int>(atoms.size()) - 1;
}

Atom& AtomWorld::spawn(int boneId, Vec2 anchorOffset,
                       const MaterialPreset& mat) {
  int idx = allocSlot();
  if (idx < 0) idx = static_cast<int>(atoms.size()) - 1;  // мир полон
  Atom& a = atoms[static_cast<std::size_t>(idx)];
  a = Atom{};
  a.mat = mat;
  a.boneId = boneId;
  a.anchorOffset = anchorOffset;
  a.active = true;
  a.phase = rng.f01() * kTau;
  a.baseSize = rng.range(mat.minSize, mat.maxSize);
  a.baseAlpha = rng.range(mat.minAlpha, mat.maxAlpha);
  a.size = a.baseSize;
  a.alpha = a.baseAlpha;
  if (mat.maxLife > 0.0) {
    a.maxLife = rng.range(mat.minLife, mat.maxLife);
    a.age = rng.range(0.0, a.maxLife);
  } else {
    a.maxLife = 0.0;
    a.age = 0.0;
  }
  a.heat = heatOfRole(mat.roleTag);
  return a;
}

Vec2 AtomWorld::anchorOf(const Atom& a, const Bone* bones, int boneCount) const {
  if (!bones || boneCount <= 0) return a.anchorOffset;
  const Bone& b = bones[clampBone(a.boneId, boneCount)];
  return b.pos + rotate(a.anchorOffset, b.angle);
}

void AtomWorld::snapToBones(const Bone* bones, int boneCount) {
  for (Atom& a : atoms) {
    if (!a.active) continue;
    a.pos = anchorOf(a, bones, boneCount) + a.anchorOffset * 0.0;
    a.vel = Vec2{0.0, 0.0};
  }
}

int AtomWorld::countActive() const {
  int n = 0;
  for (const Atom& a : atoms) n += a.active ? 1 : 0;
  return n;
}

void AtomWorld::respawn(Atom& a, const Bone* bones, int boneCount) {
  Vec2 base = anchorOf(a, bones, boneCount);
  double spread = 4.0 + 0.35 * len(a.anchorOffset);
  a.age = 0.0;
  a.maxLife = rng.range(a.mat.minLife, a.mat.maxLife);
  a.baseSize = rng.range(a.mat.minSize, a.mat.maxSize);
  a.baseAlpha = rng.range(a.mat.minAlpha, a.mat.maxAlpha);
  a.size = a.baseSize;
  a.alpha = 0.0;
  a.heat = heatOfRole(a.mat.roleTag);
  if (a.mat.stiffness <= 0.0) {  // опавший лист рождается над кроной
    a.pos = base + Vec2{rng.range(-46.0, 46.0), rng.range(-150.0, -70.0)};
    a.vel = Vec2{rng.range(-10.0, 10.0), rng.range(0.0, 12.0)};
    return;
  }
  a.pos = base + Vec2{rng.range(-spread, spread),
                      rng.range(-spread * 0.5, spread * 0.5)};
  a.vel = Vec2{rng.range(-14.0, 14.0), rng.range(-22.0, 4.0)};
}

void AtomWorld::updateFade(Atom& a) {
  if (a.maxLife <= 0.0) {
    a.alpha = a.baseAlpha;
    a.size = a.baseSize;
    return;
  }
  double t = clampd(a.age / a.maxLife, 0.0, 1.0);
  double fade = 1.0;
  if (t < 0.18) fade = t / 0.18;
  else if (t > 0.62) fade = (1.0 - t) / 0.38;
  a.alpha = a.baseAlpha * clampd(fade, 0.0, 1.0);
  a.size = a.baseSize * (0.75 + 0.5 * t);
}

void AtomWorld::stepAtom(Atom& a, const Bone* bones, int boneCount,
                         const Wind& wind, double time, double dt) {
  Vec2 anchor = anchorOf(a, bones, boneCount);
  double ks = 1.0, kd = 1.0;
  if (a.stun > 0.0) {
    a.stun -= dt;
    ks = kStunSpring;
    kd = kStunDamp;
  }
  Vec2 acc = (anchor - a.pos) * (a.mat.stiffness * ks * (1.0 / a.mat.mass)) -
             a.vel * (a.mat.damping * kd * (1.0 / a.mat.mass));
  if (a.stun > 0.0) acc.y += kStunGravity;
  double sway = 1.0 + 0.35 * std::sin(time * 2.3 + a.phase * 3.0);
  acc = acc + wind.vec * (a.mat.windSensitivity * sway);
  if (a.mat.turbulence > 0.0) {
    Vec2 c = curl2(a.pos.x * kCurlScale + a.phase * 0.37,
                   a.pos.y * kCurlScale + time * 0.11, kCurlSeed);
    acc = acc + c * (a.mat.turbulence * kCurlAmp);
  }
  acc.y -= a.mat.buoyancy;
  a.vel = a.vel + acc * dt;
  double speed = len(a.vel);
  if (speed > kMaxSpeed) a.vel = a.vel * (kMaxSpeed / speed);
  a.pos = a.pos + a.vel * dt;
  if (a.pos.y > groundY) {
    a.pos.y = groundY;
    if (a.vel.y > 0.0) a.vel.y = -a.vel.y * kBounce;
    a.vel.x *= kGroundFriction;
  }
  a.heat -= dt * kHeatCool;
  if (a.heat < 0.0) a.heat = 0.0;
  updateFade(a);
}

void AtomWorld::step(double dt, const Bone* bones, int boneCount,
                     const Wind& wind, double time) {
  dt = clampd(dt, 0.0001, 0.05);
  for (Atom& a : atoms) {
    if (!a.active) continue;
    if (a.maxLife > 0.0) {
      a.age += dt;
      if (a.age >= a.maxLife) {
        if (a.oneShot) {  // искра взмаха угасла: слот свободен
          a.active = false;
          a.alpha = 0.0;
          continue;
        }
        respawn(a, bones, boneCount);
      }
    }
    stepAtom(a, bones, boneCount, wind, time, dt);
  }
}

void AtomWorld::applyBlastImpulse(Vec2 center, double radius, Vec2 dir,
                                  double force) {
  Vec2 d = norm(dir);
  if (len(d) < 0.5) d = Vec2{0.0, -1.0};
  for (Atom& a : atoms) {
    if (!a.active) continue;
    Vec2 off = a.pos - center;
    double dist = len(off);
    if (dist > radius) continue;
    double falloff = 1.0 - dist / radius;
    Vec2 radial = dist > 1e-4 ? off * (1.0 / dist) : Vec2{0.0, 0.0};
    Vec2 shape = d * 0.85 + radial * 0.55 + Vec2{0.0, -0.45};
    a.vel = a.vel + shape * (force * falloff * kBlastScale / a.mat.mass);
    a.heat = 1.0;
    if (a.mat.stiffness > 0.0) a.stun = kStunTime * (0.55 + 0.45 * falloff);
    if (a.maxLife > 0.0 && a.age < a.maxLife * 0.35) a.age = a.maxLife * 0.35;
  }
}

}  // namespace phys // end
