// humanoid_body.cpp — раскладка атомов духа по костям: торс каплей (широкие
// плечи, узкая талия), руки и ноги по звеньям, пламя головы, хвост тумана,
// искры у кистей. Все смещения в локальных осях кости.
#include "humanoid_body.hpp"

#include <cmath>

#include "humanoid_pose.hpp"

namespace phys {

namespace {

constexpr double kPi = 3.141592653589793;

// Случайная точка внутри вытянутого эллипса радиуса rx по y и ry по x.
Vec2 ellipsoid(Rng& rng, double rx, double ry) {
  double a = rng.f01() * kPi * 2.0;
  double r = std::sqrt(rng.f01());
  return Vec2{std::cos(a) * r * rx, std::sin(a) * r * ry};
}

// Якорь в локальных осях кости: мировая точка -> смещение кости.
Vec2 localOf(const Bone& b, Vec2 world) { return rotate(world - b.pos, -b.angle); }

// Атом вдоль кости: доля t (0..1) звена, боковое смещение side.
void alongBone(AtomWorld& w, const HumanoidRig& r, Vec2 a, Vec2 b, int boneId,
               int n, const MaterialPreset& mat, double width, Rng& rng) {
  const Bone& bone = r.bones[boneId];
  for (int i = 0; i < n; ++i) {
    double t = (static_cast<double>(i) + rng.f01()) / static_cast<double>(n);
    Vec2 p = lerp(a, b, t);
    Vec2 d = norm(b - a);
    Vec2 nrm{-d.y, d.x};
    Vec2 wp = p + nrm * rng.range(-width, width);
    w.spawn(boneId, localOf(bone, wp), mat);
  }
}

// Плотное ядро: эллипс в осях кости вокруг её начала.
void cloud(AtomWorld& w, const HumanoidRig& r, int boneId, int n, double rx,
           double ry, const MaterialPreset& mat, Rng& rng) {
  const Bone& bone = r.bones[boneId];
  for (int i = 0; i < n; ++i) {
    Vec2 off = ellipsoid(rng, rx, ry);
    w.spawn(boneId, off, mat);
  }
}

// Торс каплей: широкие плечи, сужение к талии; таз — короткий клин.
void buildTorso(AtomWorld& w, const HumanoidRig& r, Rng& rng) {
  MaterialPreset core = presetSpiritCore();
  const Bone& chest = r.bones[HumanoidRig::B_CHEST];
  for (int i = 0; i < 72; ++i) {
    double y = (4.0 + rng.f01() * (kSpine - 4.0)) * r.scale;  // грудь -> таз
    double t = clampd(y / (kSpine * r.scale), 0.0, 1.0);
    double half = lerpd(25.0, 12.0, t) * r.scale;
    double u = rng.range(-1.0, 1.0);
    double x = u * half * (1.0 - 0.25 * u * u);
    w.spawn(HumanoidRig::B_CHEST, rotate(Vec2{x, y}, -chest.angle), core);
  }
  for (int i = 0; i < 10; ++i) {
    Vec2 off = ellipsoid(rng, 12.0 * r.scale, 8.0 * r.scale);
    w.spawn(HumanoidRig::B_PELVIS, off, core);
  }
}

// Плечевой пояс: два плотных сгустка по краям груди, шея — узкий столбик.
void buildUpper(AtomWorld& w, const HumanoidRig& r, Rng& rng) {
  MaterialPreset core = presetSpiritCore();
  const Bone& chest = r.bones[HumanoidRig::B_CHEST];
  for (int side = -1; side <= 1; side += 2) {
    Vec2 sh = side > 0 ? r.shoulderR : r.shoulderL;
    for (int i = 0; i < 12; ++i) {
      Vec2 off = ellipsoid(rng, 10.0 * r.scale, 8.0 * r.scale);
      w.spawn(HumanoidRig::B_CHEST, localOf(chest, sh + off), core);
    }
  }
  Vec2 a = r.chest;
  Vec2 b = r.neck + Vec2{0.0, -6.0 * r.scale};
  alongBone(w, r, a, b, HumanoidRig::B_NECK, 12, core, 6.0 * r.scale, rng);
}

// Голова: плотное ядро-капля и пламя вверх (силуэт без лица и убора).
void buildHead(AtomWorld& w, const HumanoidRig& r, Rng& rng) {
  MaterialPreset core = presetHeadCore();
  const Bone& head = r.bones[HumanoidRig::B_HEAD];
  for (int i = 0; i < 44; ++i) {
    double t = rng.f01();
    double u = rng.range(-1.0, 1.0);
    double y = (10.0 - t * 28.0) * r.scale;  // от шеи вверх до темени
    double half = (8.0 - 3.0 * t) * r.scale;
    double x = u * half * (1.0 - 0.2 * u * u);
    w.spawn(HumanoidRig::B_HEAD, localOf(head, r.head + Vec2{x, y}), core);
  }
  MaterialPreset flame = presetHeadFlame();
  for (int i = 0; i < 28; ++i) {
    double t = rng.f01();
    double y = (-14.0 - 22.0 * t) * r.scale;
    double half = (6.0 - 4.0 * t) * r.scale;
    double x = rng.range(-half, half) + std::sin(t * 5.0) * 1.6 * r.scale;
    w.spawn(HumanoidRig::B_HEAD, localOf(head, r.head + Vec2{x, y}), flame);
  }
}

// Руки: плечо, предплечье и кисть-сгусток; искры у кистей.
void buildArms(AtomWorld& w, const HumanoidRig& r, Rng& rng) {
  MaterialPreset core = presetSpiritCore();
  MaterialPreset trail = presetEnergyTrail();
  for (int side = 0; side < 2; ++side) {
    bool right = side == 1;
    int bu = right ? HumanoidRig::B_UARM_R : HumanoidRig::B_UARM_L;
    int bf = right ? HumanoidRig::B_FARM_R : HumanoidRig::B_FARM_L;
    Vec2 sh = right ? r.shoulderR : r.shoulderL;
    Vec2 el = right ? r.elbowR : r.elbowL;
    Vec2 ha = right ? r.handR : r.handL;
    alongBone(w, r, sh, el, bu, 20, core, 5.5 * r.scale, rng);
    alongBone(w, r, el, ha, bf, 20, core, 4.6 * r.scale, rng);
    const Bone& fore = r.bones[bf];
    for (int i = 0; i < 8; ++i) {
      Vec2 off = ellipsoid(rng, 5.5 * r.scale, 6.0 * r.scale);
      w.spawn(bf, localOf(fore, ha + off), core);
    }
    for (int i = 0; i < 8; ++i) {
      Vec2 off = ellipsoid(rng, 6.0 * r.scale, 6.0 * r.scale);
      w.spawn(bf, localOf(fore, ha + off), trail);
    }
  }
}

// Ноги: бедро, голень и ступня; ступня — плотный клин на земле.
void buildLegs(AtomWorld& w, const HumanoidRig& r, Rng& rng) {
  MaterialPreset core = presetSpiritCore();
  for (int side = 0; side < 2; ++side) {
    bool right = side == 1;
    int bt = right ? HumanoidRig::B_THIGH_R : HumanoidRig::B_THIGH_L;
    int bs = right ? HumanoidRig::B_SHIN_R : HumanoidRig::B_SHIN_L;
    Vec2 hip = right ? r.hipR : r.hipL;
    Vec2 kn = right ? r.kneeR : r.kneeL;
    Vec2 an = right ? r.ankleR : r.ankleL;
    Vec2 ft = right ? r.footR : r.footL;
    alongBone(w, r, hip, kn, bt, 24, core, 7.0 * r.scale, rng);
    alongBone(w, r, kn, an, bs, 22, core, 5.0 * r.scale, rng);
    const Bone& shin = r.bones[bs];
    for (int i = 0; i < 8; ++i) {
      Vec2 off = ellipsoid(rng, 9.5 * r.scale, 3.6 * r.scale);
      w.spawn(bs, localOf(shin, ft + off + Vec2{r.face * 3.0, 0.0}), core);
    }
  }
}

// Хвост тумана: клочья вдоль четырёх звеньев, мягкие и мигающие.
void buildTail(AtomWorld& w, const HumanoidRig& r, Rng& rng) {
  MaterialPreset mist = presetMistWisp();
  for (int i = 0; i < HumanoidRig::kTailSegs; ++i) {
    int bid = HumanoidRig::B_TAIL0 + i;
    const Bone& b = r.bones[bid];
    Vec2 a = r.tail[i];
    Vec2 e = i + 1 < HumanoidRig::kTailSegs ? r.tail[i + 1]
                                            : a + (a - r.tail[i - 1]);
    for (int k = 0; k < 16; ++k) {
      double t = rng.f01();
      Vec2 p = lerp(a, e, t);
      Vec2 off = ellipsoid(rng, 4.5 * r.scale, 6.5 * r.scale);
      w.spawn(bid, localOf(b, p + off), mist);
    }
  }
}

}  // namespace

void buildHumanoidAtoms(AtomWorld& world, const HumanoidRig& rig, Rng& rng) {
  buildTorso(world, rig, rng);
  buildUpper(world, rig, rng);
  buildHead(world, rig, rng);
  buildArms(world, rig, rng);
  buildLegs(world, rig, rng);
  buildTail(world, rig, rng);
}


// Гребень взмаха: плотная лента из 24 искр-энергии вдоль пути кисти.
void HumanoidRig::emitSlashArc(AtomWorld& world) {
  constexpr double kArcSparks = 24.0;
  if (state != RIG_STRIKE) return;
  if (strikeU < 0.22 || strikeU > 0.38) return;
  if (!arcPrevValid) { arcPrevHand = handR; arcPrevValid = true; }
  Vec2 a = arcPrevHand, b = handR;
  Vec2 seg = b - a;
  double sweep = len(seg);
  Vec2 tangent = sweep > 1e-4 ? seg * (1.0 / sweep) : Vec2{face * 0.8, 0.6};
  Vec2 side{-tangent.y, tangent.x};
  double want = kArcSparks - slashEmit;
  int count = static_cast<int>(want < 5.0 ? want : 5.0);
  MaterialPreset mat = presetEnergyTrail();
  mat.minSize = 1.9; mat.maxSize = 4.6; mat.minLife = 0.16; mat.maxLife = 0.40;
  mat.minAlpha = 0.55; mat.maxAlpha = 1.0;
  mat.stiffness = 2.0; mat.damping = 1.4; mat.turbulence = 0.4;
  Vec2 handDir = norm(handR - elbowR), handPerp{-handDir.y, handDir.x};
  for (int i = 0; i < count; ++i) {
    double t = (static_cast<double>(i) + 0.5) / 5.0;
    double jit = world.rng.range(-6.0, 6.0) * scale;
    Vec2 p = a + seg * t + handPerp * jit;
    double v1 = world.rng.range(140.0, 260.0) * scale;
    double v2 = world.rng.range(-40.0, 40.0) * scale;
    Vec2 vel = tangent * v1 + side * v2;
    double anchorX = world.rng.range(-30.0, 30.0);
    Atom& at = world.spawn(HumanoidRig::B_FARM_R, Vec2{anchorX, 0.0}, mat);
    at.oneShot = true; at.pos = p; at.vel = vel; at.heat = 1.0; at.stun = 0.0;
    at.alpha = 1.0; at.size = at.baseSize; at.age = at.maxLife * 0.05;
  }
  slashEmit += static_cast<double>(count);
  arcPrevHand = handR;
}

}  // namespace phys // end
