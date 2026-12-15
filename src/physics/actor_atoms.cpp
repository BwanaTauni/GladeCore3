// actor_atoms.cpp — сборка и движение облака атомов героя: кости, пламя, шарф.
#include "actor_atoms.hpp"

#include <cmath>

namespace phys {

using core::Vec2;

namespace {

constexpr float kLimbStiff = 34.f;
constexpr float kLimbDamp = 11.f;
constexpr float kStiffMin = 8.f;

// Детерминированный псевдослучай: 0..1 по целому ключу.
float hash01(std::uint32_t v) {
  v ^= v >> 16;
  v *= 0x7feb352du;
  v ^= v >> 15;
  v *= 0x846ca68bu;
  v ^= v >> 16;
  return static_cast<float>(v & 0xFFFFFFu) / 16777216.f;
}

// Добавить атом; лишние сверх kMaxAtoms отбрасываются.
BodyAtom* addAtom(ActorAtomCloud& c, std::uint8_t bone, std::uint8_t mat,
                  float stiff, float damp, float phase) {
  if (c.count >= ActorAtomCloud::kMaxAtoms) return nullptr;
  BodyAtom& a = c.atoms[static_cast<std::size_t>(c.count++)];
  a.boneId = bone;
  a.matId = mat;
  a.stiffness = stiff;
  a.damping = damp;
  a.phase = phase;
  return &a;
}

// Пламя головы: 28 атомов — 9 ядро (mat 2), 19 языков (mat 3).
// Кластер висит над плечами: якорь головы минус 30 px вверх.
void buildHead(ActorAtomCloud& c) {
  for (int i = 0; i < 28; ++i) {
    float a = static_cast<float>(i) * 2.399963f;
    bool core = i < 9;
    float rnd = hash01(static_cast<std::uint32_t>(i * 7 + 1));
    float rad = core ? 1.2f + 1.8f * rnd : 3.2f + 3.0f * rnd;
    Vec2 off{std::cos(a) * rad, std::sin(a) * rad * 1.1f - 30.f};
    BodyAtom* at = addAtom(c, 2, core ? 2 : 3, core ? 46.f : 15.f,
                           core ? 9.f : 5.f, static_cast<float>(i) * 0.7f);
    if (at) at->localOffset = off;
  }
}

// Торс: 55 атомов — плечи 16 px, талия 12 px; кора (mat 1) или ткань (mat 0).
void buildTorso(ActorAtomCloud& c, bool armor) {
  std::uint8_t mat = armor ? 1 : 0;
  for (int i = 0; i < 55; ++i) {
    float u = hash01(static_cast<std::uint32_t>(i * 13 + 5));
    float v = hash01(static_cast<std::uint32_t>(i * 29 + 11));
    Vec2 off;
    if (i < 15) {
      float sx = (i % 2 == 0 ? 1.f : -1.f) * (4.5f + 3.5f * u);
      off = Vec2{sx, -21.f + 3.f * v};
    } else {
      float halfW = 7.5f - 1.8f * v;
      off = Vec2{(u * 2.f - 1.f) * halfW, -20.f + 13.f * v};
    }
    BodyAtom* at = addAtom(c, 1, mat, 40.f, 10.f,
                           static_cast<float>(i) * 0.5f);
    if (at) at->localOffset = off;
  }
}

// Конечность: атомы вдоль отрезка a..b, кость 3..6, разброс поперёк.
void buildLimb(ActorAtomCloud& c, Vec2 base, Vec2 mid, Vec2 end,
               std::uint8_t bone, int n, std::uint8_t mat, int seed,
               float jitter) {
  for (int i = 0; i < n; ++i) {
    float t = (static_cast<float>(i) + 0.5f) / static_cast<float>(n);
    t = t * 2.f;
    Vec2 p = t <= 1.f ? base + (mid - base) * t : mid + (end - mid) * (t - 1.f);
    Vec2 jit{hash01(static_cast<std::uint32_t>(i * 5 + seed)) - 0.5f,
             hash01(static_cast<std::uint32_t>(i * 9 + seed * 3)) - 0.5f};
    Vec2 anchor = bone == 3 ? (mid + end) * 0.5f
                 : bone == 4 ? (mid + end) * 0.5f
                 : bone == 5 ? (base + end) * 0.5f : (base + end) * 0.5f;
    Vec2 off = p - anchor + jit * jitter;
    BodyAtom* at = addAtom(c, bone, mat, kLimbStiff, kLimbDamp,
                           static_cast<float>(i + seed) * 0.6f);
    if (at) at->localOffset = off;
  }
}

// Шарф: 45 атомов вдоль ленты; низкая жёсткость — развеваются, сыплют искры.
void buildScarf(ActorAtomCloud& c) {
  for (int i = 0; i < 45; ++i) {
    float f = 5.f * static_cast<float>(i) / 44.f;
    std::uint8_t mat = (i % 5 == 0) ? 5 : 0;
    BodyAtom* at = addAtom(c, 7, mat, 10.f, 4.5f,
                           static_cast<float>(i) * 0.31f);
    if (at) at->link = f;
  }
}

// Топор: 24 жёстких атома дерева и стали вдоль рукояти.
void buildTool(ActorAtomCloud& c) {
  for (int i = 0; i < 24; ++i) {
    float t = static_cast<float>(i) / 23.f;
    bool steel = i >= 17;
    Vec2 off{t * 16.f, steel ? (hash01(static_cast<std::uint32_t>(i)) - 0.5f) * 4.f
                             : 0.f};
    BodyAtom* at = addAtom(c, 8, steel ? 4 : 1, steel ? 78.f : 70.f, 12.f,
                           static_cast<float>(i) * 0.4f);
    if (at) at->localOffset = off;
  }
}

// Ведущая поправка: при движении героя компенсируем отставание пружины,
// чтобы облако не отставало от корпуса (опережение = damp/stiff * скорость).
Vec2 leadOf(const ActorRig& r, const BodyAtom& a) {
  if (a.stiffness < 1e-3f) return Vec2{0.f, 0.f};
  return r.prevVel * (a.damping / a.stiffness);
}

// Целевая точка атома в мировых координатах.
Vec2 targetOf(const ActorRig& r, const BodyAtom& a, float time) {
  Vec2 p{0.f, 0.f};
  switch (a.boneId) {
    case 0: p = r.hip + a.localOffset; break;
    case 1: p = r.chest + a.localOffset; break;
    case 2: p = r.head + Vec2{a.localOffset.x,
                              a.localOffset.y * 0.92f}; break;
    case 3: p = (r.elbowL + r.handL) * 0.5f + a.localOffset; break;
    case 4: p = (r.elbowR + r.handR) * 0.5f + a.localOffset; break;
    case 5: p = (r.hip + r.footL) * 0.5f + a.localOffset; break;
    case 6: p = (r.hip + r.footR) * 0.5f + a.localOffset; break;
    case 7: {
      float f = a.link;
      int i = static_cast<int>(f);
      if (i > ActorRig::kScarfSegs - 2) i = ActorRig::kScarfSegs - 2;
      float t = f - static_cast<float>(i);
      Vec2 seg = r.scarf[i] + (r.scarf[i + 1] - r.scarf[i]) * t;
      Vec2 d = r.scarf[i + 1] - r.scarf[i];
      Vec2 side = core::norm(Vec2{-d.y, d.x});
      float jit = hash01(static_cast<std::uint32_t>(a.phase * 1000.f) + 13u) -
                  0.5f;
      p = seg + side * (jit * 4.5f);
      break;
    }
    default: {
      Vec2 dir = core::fromAngle(r.swingAngle);
      Vec2 side{-dir.y, dir.x};
      p = r.handR + dir * a.localOffset.x + side * a.localOffset.y;
      break;
    }
  }
  float tt = time * 2.1f + a.phase;
  Vec2 curl{std::sin(tt + a.localOffset.y * 0.4f),
            std::cos(tt * 0.8f + a.localOffset.x * 0.4f)};
  p = p + curl * (a.boneId == 2 ? 1.8f : (a.boneId == 7 ? 0.9f : 0.4f));
  return p + leadOf(r, a);
}

// Интеграция одного атома: пружина к цели, демпфер, ветер, жар.
void stepAtom(BodyAtom& a, const ActorRig& r, const Wind& wind, float time,
              float dt, bool swinging) {
  Vec2 target = targetOf(r, a, time);
  Vec2 acc = (target - a.pos) * a.stiffness - a.vel * a.damping;
  acc = acc + wind.at(a.pos, wind.time) * 0.25f;
  if (a.boneId == 2) {
    acc.y -= 14.f;
    float fl = 0.55f + 0.35f * std::sin(time * 8.f + a.phase);
    a.heat = core::clampf(fl, 0.f, 1.f);
    if (a.matId == 2) a.heat = 1.f;
  }
  if (swinging && (a.boneId == 3 || a.boneId == 4 || a.boneId == 8))
    a.heat = 1.f;
  a.vel = a.vel + acc * dt;
  a.pos = a.pos + a.vel * dt;
  a.heat -= dt * 0.9f;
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
  buildHead(*this);
  buildTorso(*this, hasArmor);
  Vec2 shL = rig.chest + Vec2{-8.5f, -17.f};
  Vec2 shR = rig.chest + Vec2{8.5f, -17.f};
  buildLimb(*this, shL, rig.elbowL, rig.handL, 3, 14, 0, 5, 2.2f);
  buildLimb(*this, shR, rig.elbowR, rig.handR, 4, 14, 0, 17, 2.2f);
  Vec2 knee = Vec2{0.f, 11.f};
  buildLimb(*this, rig.hip, rig.hip + knee, rig.footL, 5, 16, 1, 23, 3.0f);
  buildLimb(*this, rig.hip, rig.hip + knee, rig.footR, 6, 16, 1, 29, 3.0f);
  buildScarf(*this);
  if (hasAxe) buildTool(*this);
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
    float sp = a.stiffness > kStiffMin ? force * (kStiffMin / a.stiffness)
                                       : force;
    if (a.stiffness < 20.f) sp *= 1.6f;
    a.vel = a.vel + radial * sp + d * (sp * 0.55f);
    a.heat = 1.f;
  }
}

}  // namespace phys end
