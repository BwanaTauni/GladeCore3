// actor_atoms.cpp — физика облака атомов героя: пружины к костям, ветер, тяга
// дыма, жар от замаха и разлёт от удара.
#include "actor_atoms.hpp"

#include <cmath>

#include "actor_atoms_fill.hpp"

namespace phys {

using core::Vec2;

namespace {

constexpr float kStiffMin = 8.f;

float hash01(std::uint32_t v) {
  v ^= v >> 16;
  v *= 0x7feb352du;
  v ^= v >> 15;
  v *= 0x846ca68bu;
  v ^= v >> 16;
  return static_cast<float>(v & 0xFFFFFFu) / 16777216.f;
}

// Точка плаща по доле link: интерполяция по ленте rig.cape.
Vec2 capePoint(const ActorRig& r, const BodyAtom& a) {
  float f = a.link;
  int i = static_cast<int>(f);
  if (i > ActorRig::kCapeSegs - 2) i = ActorRig::kCapeSegs - 2;
  float t = f - static_cast<float>(i);
  Vec2 seg = r.cape[i] + (r.cape[i + 1] - r.cape[i]) * t;
  Vec2 d = r.cape[i + 1] - r.cape[i];
  Vec2 side = core::norm(Vec2{-d.y, d.x});
  float jit = hash01(static_cast<std::uint32_t>(a.phase * 1000.f) + 13u) - 0.5f;
  return seg + side * (jit * 3.2f * r.scale + a.localOffset.x * r.scale);
}

}  // namespace

// Якорь кости в логических px мира (контракт actor_atoms_fill.hpp).
Vec2 anchorOf(const ActorRig& r, std::uint8_t bone) {
  switch (bone) {
    case 0: return r.hip;
    case 1: return r.chest;
    case 2: return r.head;
    case 3: return r.shoulderL;
    case 4: return r.shoulderR;
    case 5: case 6: return r.hip;
    case 9: return r.elbowL;
    case 10: return r.elbowR;
    case 11: return r.kneeL;
    case 12: return r.kneeR;
    case 13: return r.ankleL;
    case 14: return r.ankleR;
    case 15: return r.handL;
    case 16: return r.handR;
    default: return r.handR;
  }
}

namespace {

// Ведущая поправка: компенсировать отставание пружины при беге героя.
Vec2 leadOf(const ActorRig& r, const BodyAtom& a) {
  if (a.stiffness < 1e-3f) return Vec2{0.f, 0.f};
  return r.prevVel * (a.damping / a.stiffness);
}

// Целевая точка атома в мировых координатах.
Vec2 targetOf(const ActorRig& r, const BodyAtom& a, float time) {
  Vec2 p{0.f, 0.f};
  if (a.boneId == 7) {
    p = capePoint(r, a);
  } else if (a.boneId == 8) {
    Vec2 dir = core::fromAngle(r.swingAngle);
    Vec2 side{-dir.y, dir.x};
    p = r.handR + dir * (a.localOffset.x * r.scale) +
        side * (a.localOffset.y * r.scale);
  } else {
    Vec2 off{r.face * a.localOffset.x, a.localOffset.y};
    p = anchorOf(r, a.boneId) + off * r.scale;
  }
  float tt = time * 2.1f + a.phase;
  float amp = a.stiffness < 40.f ? 1.4f : 0.35f;
  Vec2 curl{std::sin(tt + a.localOffset.y * 0.4f),
            std::cos(tt * 0.8f + a.localOffset.x * 0.4f)};
  if (a.matId == 3 || a.matId == 5) curl.x = std::sin(tt * 0.7f) * 0.8f;
  return p + curl * (amp * r.scale) + leadOf(r, a);
}

// Интеграция одного атома: пружина, ветер, тяга дыма и жар.
void stepAtom(BodyAtom& a, const ActorRig& r, const Wind& wind, float time,
              float dt, bool swinging) {
  Vec2 target = targetOf(r, a, time);
  Vec2 acc = (target - a.pos) * a.stiffness - a.vel * a.damping;
  acc = acc + wind.at(a.pos, wind.time) * (a.stiffness < 40.f ? 0.85f : 0.18f);
  bool smoke = a.matId == 3 || a.matId == 5;
  if (smoke) {
    acc.y -= 17.f;  // тёплая тяга вверх: дым и угольки
    acc.x += std::sin(time * 1.7f + a.phase) * 9.f;
  }
  bool eye = a.boneId == 2 && a.matId == 2;
  if (eye) a.heat = 0.82f + 0.18f * std::sin(time * 5.f + a.phase);
  if (swinging && (a.boneId == 4 || a.boneId == 8 || a.boneId == 10 ||
                   a.boneId == 16))
    a.heat = 1.f;
  if (a.boneId == 1 && a.matId == 2 && a.heat < 0.68f) a.heat = 0.68f;
  a.vel = a.vel + acc * dt;
  a.pos = a.pos + a.vel * dt;
  if (!eye) a.heat -= dt * 0.9f;
  if (a.heat < 0.f) a.heat = 0.f;
}

}  // namespace

void ActorAtomCloud::rebuild(const ActorRig& rig, bool hasArmor,
                             bool hasHelmet, bool hasAxe) {
  count = 0;
  std::uint8_t g = 0;
  if (hasArmor) g |= 1;
  if (hasHelmet) g |= 2;
  if (hasAxe) g |= 4;
  gear = g;
  fillCloud(*this, rig, hasArmor, hasHelmet, hasAxe);
  for (int i = 0; i < count; ++i) {
    BodyAtom& a = atoms[static_cast<std::size_t>(i)];
    a.pos = targetOf(rig, a, 0.f);
  }
  init = true;
}

void ActorAtomCloud::update(float dt, const ActorRig& rig, const Wind& wind,
                            float time, bool swinging) {
  if (!init) return;
  dt = core::clampf(dt, 0.0001f, 0.05f);
  for (int i = 0; i < count; ++i)
    stepAtom(atoms[static_cast<std::size_t>(i)], rig, wind, time, dt,
             swinging);
}

void ActorAtomCloud::shatterImpulse(Vec2 origin, Vec2 dir, float force) {
  Vec2 d = core::norm(dir);
  if (core::len(d) < 1e-4f) d = Vec2{0.f, -1.f};
  for (int i = 0; i < count; ++i) {
    BodyAtom& a = atoms[static_cast<std::size_t>(i)];
    Vec2 radial = core::norm(a.pos - origin);
    float k = a.stiffness > 1e-3f ? 60.f / a.stiffness : 1.f;
    if (k > 1.f) k = 1.f;
    if (k < 0.35f) k = 0.35f;
    float sp = force * k;
    if (a.stiffness < 40.f) sp *= 1.6f;
    a.vel = a.vel + radial * sp + d * (sp * 0.55f);
    a.heat = 1.f;
  }
}

}  // namespace phys end
