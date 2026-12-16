// actor_atoms_fill.cpp — сборка атомов героя по ролям: тёмный капюшон, широкая
// мантия, броня и пояс, руки и ноги, плащ 7 сегментов, стальной топор, дым и искры.
#include "actor_atoms_fill.hpp"

#include <cmath>

namespace phys {

using core::Vec2;

namespace {

constexpr float kGold = 2.399963f;  // золотой угол спирали раскладки
constexpr float kPi = 3.1415927f;

float hash01(std::uint32_t v) {
  v ^= v >> 16;
  v *= 0x7feb352du;
  v ^= v >> 15;
  v *= 0x846ca68bu;
  v ^= v >> 16;
  return static_cast<float>(v & 0xFFFFFFu) / 16777216.f;
}

// Добавить атом с ролью: жёсткость, демпфер, размер (px буфера), прозрачность.
BodyAtom* add(ActorAtomCloud& c, std::uint8_t bone, std::uint8_t mat,
              float k, float d, float size, float alpha) {
  if (c.count >= ActorAtomCloud::kMaxAtoms) return nullptr;
  BodyAtom& a = c.atoms[static_cast<std::size_t>(c.count++)];
  a.boneId = bone;
  a.matId = mat;
  a.stiffness = k;
  a.damping = d;
  a.size = size;
  a.alpha = alpha;
  a.phase = static_cast<float>(c.count) * 0.47f;
  return &a;
}

// Атом по смещению от якоря кости (стойка «лицом вправо», логические px).
BodyAtom* putAt(ActorAtomCloud& c, std::uint8_t bone, std::uint8_t mat,
                Vec2 off, float k, float d, float size, float alpha) {
  BodyAtom* a = add(c, bone, mat, k, d, size, alpha);
  if (a) a->localOffset = off;
  return a;
}

// Звено конечности: атомы вдоль отрезка a..b с поперечным разбросом rad.
void segAtoms(ActorAtomCloud& c, const ActorRig& rig, Vec2 a, Vec2 b,
              std::uint8_t bone, int n, std::uint8_t mat, float k, float d,
              float rad, std::uint32_t seed) {
  Vec2 an = anchorOf(rig, bone);
  Vec2 dir = b - a;
  float l = core::len(dir);
  float inv = l > 1e-4f ? 1.f / l : 0.f;
  Vec2 nrm{-dir.y * inv, dir.x * inv};
  for (int i = 0; i < n; ++i) {
    float t = (static_cast<float>(i) + 0.5f) / static_cast<float>(n);
    float u = hash01(seed + static_cast<std::uint32_t>(i * 7));
    float v = hash01(seed + static_cast<std::uint32_t>(i * 17 + 3));
    float j = hash01(seed + static_cast<std::uint32_t>(i * 23 + 5));
    Vec2 p = a + dir * t + nrm * ((u - 0.5f) * 2.f * rad) +
             dir * ((v - 0.5f) * 2.f * inv);
    BodyAtom* at = add(c, bone, mat, k + 25.f * j, d, 3.5f + 0.7f * j,
                       0.95f + 0.05f * j);
    if (at) {
      // Смещение в базовых координатах (лицом вправо): мир снимаем по развороту.
      Vec2 d0 = p - an;
      at->localOffset = Vec2{d0.x * rig.face, d0.y};
    }
  }
}

// Капюшон: тёмный куколь, прорезь глаз (свечение), ободок шлема поверх.
void buildHood(ActorAtomCloud& c, bool helmet) {
  for (int i = 0; i < 54; ++i) {
    float rr = std::sqrt((static_cast<float>(i) + 0.5f) / 54.f);
    float a = static_cast<float>(i) * kGold;
    float j = hash01(static_cast<std::uint32_t>(i * 7 + 3));
    Vec2 off{std::cos(a) * rr * 7.2f, std::sin(a) * rr * 7.6f - 2.4f};
    bool rim = helmet && off.y < -4.2f && rr > 0.62f;
    putAt(c, 2, rim ? 1 : 6, off, 210.f + 45.f * j, 13.f, 3.5f + 0.7f * j,
          0.95f + 0.05f * j);
  }
  for (int i = 0; i < 6; ++i) {  // пара светящихся глаз под капюшоном
    bool right = (i % 2) == 0;
    float t = static_cast<float>(i / 2) / 2.f;
    Vec2 off{(right ? 2.6f : 0.4f) + 0.7f * t, -1.1f + 0.25f * t};
    BodyAtom* at = putAt(c, 2, 2, off, 235.f, 12.f, 2.0f, 0.92f);
    if (at) at->heat = 0.8f;
  }
}

// Дым и искры над капюшоном: лёгкие, тянутся вверх тёплой тягой.
void buildHoodSmoke(ActorAtomCloud& c) {
  for (int i = 0; i < 16; ++i) {
    float u = hash01(static_cast<std::uint32_t>(i * 13 + 5));
    float v = hash01(static_cast<std::uint32_t>(i * 29 + 11));
    Vec2 off{(u - 0.5f) * 8.5f, -9.5f - v * 12.f};
    std::uint8_t mat = (i % 6 == 0) ? 5 : 3;
    BodyAtom* at = putAt(c, 2, mat, off, 28.f + 14.f * v, 5.5f + 1.5f * u,
                         1.1f + 0.9f * u, 0.22f + 0.38f * v);
    if (at && mat == 5) at->heat = 0.8f;
  }
}

// Торс: широкая наплечная мантия, броня груди (или ткань), пояс, ядро-искры.
void buildTorso(ActorAtomCloud& c, bool armor) {
  for (int i = 0; i < 84; ++i) {
    float u = hash01(static_cast<std::uint32_t>(i * 13 + 5));
    float v = hash01(static_cast<std::uint32_t>(i * 29 + 11));
    float j = hash01(static_cast<std::uint32_t>(i * 7 + 1));
    float x = (u * 2.f - 1.f) * 11.2f;
    float y = -3.5f + v * 8.5f;
    if (std::fabs(x) > 8.5f && y > 2.5f) y = 2.5f - 1.5f * v;
    putAt(c, 1, 6, Vec2{x, y}, 200.f + 50.f * j, 13.f, 3.6f + 0.7f * j,
          0.95f + 0.05f * j);
  }
  for (int i = 0; i < 54; ++i) {
    float u = hash01(static_cast<std::uint32_t>(i * 17 + 3));
    float v = hash01(static_cast<std::uint32_t>(i * 31 + 7));
    float j = hash01(static_cast<std::uint32_t>(i * 5 + 9));
    float halfW = 6.8f - 1.2f * v;
    putAt(c, 1, armor ? 1 : 0, Vec2{(u * 2.f - 1.f) * halfW, 4.f + v * 13.f},
          210.f + 45.f * j, 14.f, 3.5f + 0.7f * j, 0.95f + 0.05f * j);
  }
  for (int i = 0; i < 10; ++i) {  // тяжёлый пояс
    float t = static_cast<float>(i) / 9.f;
    putAt(c, 1, 1, Vec2{-6.8f + 13.6f * t, 16.6f}, 240.f, 15.f, 3.9f, 1.f);
  }
  for (int i = 0; i < 8; ++i) {  // искры тайного ядра в груди
    float a = static_cast<float>(i) * kGold;
    float r = 0.9f + 1.8f * hash01(static_cast<std::uint32_t>(i * 3 + 1));
    float sz = 1.8f + 0.5f * hash01(static_cast<std::uint32_t>(i * 5 + 2));
    BodyAtom* at = putAt(c, 1, 2, Vec2{0.4f + std::cos(a) * r,
                                       10.5f + std::sin(a) * r},
                         220.f, 12.f, sz, 0.8f);
    if (at) at->heat = 0.72f;
  }
}

// Рука: рукав плеча и предплечья (тёмная ткань), тяжёлая латная кисть.
void buildArm(ActorAtomCloud& c, const ActorRig& rig, bool left) {
  Vec2 sh = left ? rig.shoulderL : rig.shoulderR;
  Vec2 el = left ? rig.elbowL : rig.elbowR;
  Vec2 ha = left ? rig.handL : rig.handR;
  std::uint8_t bu = left ? 3 : 4, bf = left ? 9 : 10, bh = left ? 15 : 16;
  std::uint32_t sd = left ? 101u : 211u;
  segAtoms(c, rig, sh, el, bu, 22, 6, 210.f, 13.f, 1.9f, sd);
  segAtoms(c, rig, el, ha, bf, 18, 6, 220.f, 13.f, 1.6f, sd + 40u);
  for (int i = 0; i < 10; ++i) {
    float a = static_cast<float>(i) * kGold;
    float r = 1.0f + 1.2f * hash01(sd + 90u + static_cast<std::uint32_t>(i));
    BodyAtom* at = add(c, bh, 1, 230.f, 14.f, 3.5f, 1.f);
    if (at) at->localOffset = Vec2{std::cos(a) * r, std::sin(a) * r * 1.15f};
  }
}

// Нога: бедро (ткань), голень (понежи), тяжёлый сапог.
void buildLeg(ActorAtomCloud& c, const ActorRig& rig, bool left) {
  Vec2 knee = left ? rig.kneeL : rig.kneeR;
  Vec2 ank = left ? rig.ankleL : rig.ankleR;
  std::uint8_t bt = left ? 5 : 6, bs = left ? 11 : 12, bb = left ? 13 : 14;
  std::uint32_t sd = left ? 307u : 419u;
  segAtoms(c, rig, rig.hip, knee, bt, 24, 0, 210.f, 13.f, 2.3f, sd);
  segAtoms(c, rig, knee, ank, bs, 20, 1, 230.f, 14.f, 2.1f, sd + 40u);
  for (int i = 0; i < 16; ++i) {
    float u = hash01(sd + 77u + static_cast<std::uint32_t>(i * 5));
    float v = hash01(sd + 88u + static_cast<std::uint32_t>(i * 9));
    BodyAtom* at = add(c, bb, 1, 240.f, 15.f, 3.8f + 0.6f * v, 1.f);
    if (at) at->localOffset = Vec2{(u * 2.f - 1.f) * 3.4f + 0.8f,
                                   -2.6f + v * 3.2f};
  }
}

// Плащ: лоскуты вдоль ленты от ворота до рваного низа, чем ниже тем мягче.
void buildCape(ActorAtomCloud& c) {
  const int n = 112;
  for (int i = 0; i < n; ++i) {
    float o = static_cast<float>(i) / static_cast<float>(n - 1);
    float u = hash01(static_cast<std::uint32_t>(i * 11 + 3));
    float v = hash01(static_cast<std::uint32_t>(i * 19 + 7));
    float side = (u * 2.f - 1.f) * (1.4f + 4.6f * o);
    BodyAtom* at = add(c, 7, o < 0.1f ? 6 : 0, 95.f - 40.f * o,
                       13.f - 4.f * o, 2.f + v, 0.65f + 0.25f * v);
    if (at) {
      at->link = o * static_cast<float>(ActorRig::kCapeSegs - 1);
      at->localOffset = Vec2{side, 0.f};
    }
  }
}

// Топор: древко из дерева и стальное лезвие полумесяцем у острия.
void buildTool(ActorAtomCloud& c) {
  for (int i = 0; i < 20; ++i) {
    float t = (static_cast<float>(i) + 0.5f) / 20.f;
    BodyAtom* at = add(c, 8, 1, 230.f, 15.f, 3.6f, 1.f);
    if (at) at->localOffset = Vec2{t * 20.f, 0.f};
  }
  for (int i = 0; i < 10; ++i) {
    float t = static_cast<float>(i) / 9.f;
    BodyAtom* at = add(c, 8, 4, 245.f, 16.f, 3.4f + 0.7f * std::sin(t * kPi),
                       0.98f);
    if (at) at->localOffset = Vec2{16.5f + 5.5f * std::sin(t * kPi),
                                   (t - 0.5f) * 9.f};
  }
}

// Атмосфера: дым с плеч, угольки над плечами и мантией.
void buildWisps(ActorAtomCloud& c, const ActorRig& rig) {
  for (int i = 0; i < 24; ++i) {
    bool left = (i % 2) == 0;
    std::uint8_t bone = left ? 3 : 4;
    float u = hash01(static_cast<std::uint32_t>(i * 17 + 1));
    float v = hash01(static_cast<std::uint32_t>(i * 23 + 7));
    Vec2 off{(u - 0.5f) * 6.f, -3.f - v * 8.f};
    putAt(c, bone, 3, off, 26.f + 18.f * v, 6.f, 1.f + 0.9f * u,
          0.2f + 0.38f * v);
  }
  for (int i = 0; i < 10; ++i) {
    float u = hash01(static_cast<std::uint32_t>(i * 13 + 9));
    float v = hash01(static_cast<std::uint32_t>(i * 27 + 4));
    BodyAtom* at = putAt(c, 1, 5, Vec2{(u - 0.5f) * 17.f, -5.f - v * 8.f},
                         30.f + 10.f * v, 5.5f, 1.2f + 0.7f * u,
                         0.5f + 0.3f * v);
    if (at) at->heat = 0.8f;
  }
}

}  // namespace

void fillCloud(ActorAtomCloud& c, const ActorRig& rig, bool hasArmor,
               bool hasHelmet, bool hasAxe) {
  buildHood(c, hasHelmet);
  buildHoodSmoke(c);
  buildTorso(c, hasArmor);
  buildArm(c, rig, true);
  buildArm(c, rig, false);
  buildLeg(c, rig, true);
  buildLeg(c, rig, false);
  buildCape(c);
  if (hasAxe) buildTool(c);
  buildWisps(c, rig);
}

}  // namespace phys end
