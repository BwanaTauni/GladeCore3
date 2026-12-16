// atomic_mesh.cpp — шаг пружинных атомов плоти и мигающей ауры, ударная волна,
// перепривязка к костям сетки.
#include "atomic_mesh.hpp"

namespace phys {

namespace {

int clampNode(int id, int nodeCount) {
  if (id < 0) return 0;
  return id >= nodeCount ? nodeCount - 1 : id;
}

}  // namespace

Atom& AtomicMesh::addBody(int node, Vec2 local, const MaterialPreset& mat) {
  Atom a;
  a.mat = mat;
  a.boneId = node;
  a.anchorOffset = local;
  a.phase = rng.f01() * kTau;
  a.baseSize = rng.range(mat.minSize, mat.maxSize);
  a.size = a.baseSize;
  a.baseAlpha = rng.range(mat.minAlpha, mat.maxAlpha);
  a.alpha = a.baseAlpha;
  a.maxLife = 0.0;
  a.active = true;
  a.heat = mat.roleTag == RoleMonsterAura ? 0.9 : 0.0;
  Vec2 p = nodes[clampNode(node, nodeCount)].pos +
           rotate(local, nodes[clampNode(node, nodeCount)].angle);
  a.pos = p;
  atoms.push_back(a);
  return atoms.back();
}

void AtomicMesh::addAura(int node, const MaterialPreset& mat) {
  Atom a;
  a.mat = mat;
  a.boneId = node;
  a.phase = rng.f01() * kTau;
  a.maxLife = rng.range(mat.minLife, mat.maxLife);
  a.age = rng.range(0.0, a.maxLife);
  a.baseSize = rng.range(mat.minSize, mat.maxSize);
  a.size = a.baseSize;
  a.baseAlpha = rng.range(mat.minAlpha, mat.maxAlpha);
  a.alpha = a.baseAlpha;
  a.heat = 0.95;
  a.active = true;
  a.anchorOffset = Vec2{rng.range(-1.0, 1.0) * 26.0,
                        rng.range(-1.0, 1.0) * 12.0};
  a.pos = nodes[clampNode(node, nodeCount)].pos + a.anchorOffset;
  a.vel = Vec2{rng.range(-8.0, 8.0), rng.range(-20.0, 0.0)};
  aura.push_back(a);
}

Vec2 AtomicMesh::anchorOf(const Atom& a) const {
  const MeshNode& n = nodes[clampNode(a.boneId, nodeCount)];
  return n.pos + rotate(a.anchorOffset, n.angle);
}

void AtomicMesh::snapAll() {
  for (Atom& a : atoms) {
    a.pos = anchorOf(a);
    a.vel = Vec2{0.0, 0.0};
  }
  for (Atom& a : aura) {
    a.pos = anchorOf(a) + a.anchorOffset * 0.3;
    a.vel = Vec2{0.0, 0.0};
  }
}

// Плоть: пружина к кости, слабеющая при вспышке (атомы разлетаются и
// собираются обратно), плюс вихри и ветер.
void AtomicMesh::step(double dt, const Wind& wind, double time,
                      double flash) {
  dt = clampd(dt, 0.0001, 0.05);
  double weaken = 1.0 - 0.72 * clampd(flash, 0.0, 1.0);
  for (Atom& a : atoms) {
    Vec2 target = anchorOf(a) +
                  Vec2{std::sin(time * 2.4 + a.phase) * 1.6, 0.0};
    double k = a.mat.stiffness * weaken;
    Vec2 acc = (target - a.pos) * k - a.vel * a.mat.damping;
    acc = acc + wind.vec * (a.mat.windSensitivity * 0.7);
    Vec2 c = curl2(a.pos.x * 0.02 + a.phase, a.pos.y * 0.02 + time * 0.1,
                   0x3C0DEu);
    acc = acc + c * (a.mat.turbulence * 24.0 * (1.0 + 2.0 * flash));
    a.vel = a.vel + acc * dt;
    a.pos = a.pos + a.vel * dt;
    if (a.pos.y > 0.0) {
      a.pos.y = 0.0;
      if (a.vel.y > 0.0) a.vel.y = -a.vel.y * 0.3;
      a.vel.x *= 0.72;
    }
    a.heat = clampd(a.heat - dt * 1.1, 0.0, 1.0);
  }
  // Аура: рождается заново, всплывает, гаснет; при вспышке ярче и быстрее.
  double speedUp = 1.0 + 2.4 * flash;
  for (Atom& a : aura) {
    a.age += dt * speedUp;
    if (a.age >= a.maxLife) {
      a.age = 0.0;
      a.maxLife = rng.range(a.mat.minLife, a.mat.maxLife);
      a.pos = anchorOf(a) + Vec2{rng.range(-56.0, 56.0),
                                 rng.range(-40.0, 20.0)};
      a.vel = Vec2{rng.range(-10.0, 10.0), rng.range(-24.0, -4.0)};
    }
    Vec2 acc = (anchorOf(a) - a.pos) * (a.mat.stiffness * 0.6) -
               a.vel * a.mat.damping;
    acc = acc + wind.vec * (a.mat.windSensitivity * 0.8);
    acc.y -= a.mat.buoyancy * 0.35;
    a.vel = a.vel + acc * dt;
    a.pos = a.pos + a.vel * dt;
    double t = clampd(a.age / a.maxLife, 0.0, 1.0);
    double fade = t < 0.2 ? t / 0.2 : (t > 0.6 ? (1.0 - t) / 0.4 : 1.0);
    a.alpha = a.baseAlpha * clampd(fade, 0.0, 1.0);
    a.size = a.baseSize * (0.8 + 0.45 * t);
    a.heat = clampd(0.9 - 0.35 * t + 0.2 * flash, 0.0, 1.0);
  }
}

void AtomicMesh::blast(Vec2 center, double radius, Vec2 dir, double force) {
  Vec2 d = norm(dir);
  for (Atom& a : atoms) {
    Vec2 off = a.pos - center;
    double dist = len(off);
    if (dist > radius) continue;
    double fall = 1.0 - dist / radius;
    Vec2 radial = dist > 1e-4 ? off * (1.0 / dist) : Vec2{0.0, 0.0};
    Vec2 kick = (d * 0.75 + radial * 0.7 + Vec2{0.0, -0.35}) *
                (force * fall * 0.85);
    a.vel = a.vel + kick * (1.0 / a.mat.mass);
    a.heat = 1.0;
  }
  for (Atom& a : aura) {
    Vec2 off = a.pos - center;
    double dist = len(off);
    if (dist > radius * 1.2) continue;
    double fall = 1.0 - dist / (radius * 1.2);
    a.vel = a.vel + (d * 0.8 + Vec2{0.0, -0.5}) * (force * fall * 1.2);
    a.heat = 1.0;
  }
}

}  // namespace phys // end
