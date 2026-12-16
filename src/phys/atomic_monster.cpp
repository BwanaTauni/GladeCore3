// atomic_monster.cpp — раскладка костей громилы (горб, руки до земли, голова
// в плечах), сборка 260 атомов, дыхание, отшатывание и разлёт плоти.
#include "atomic_monster.hpp"

#include <cmath>

namespace phys {

namespace {

constexpr double kRecoilDecay = 2.6;
constexpr double kFlashDecay = 1.15;
constexpr double kFlashWeaken = 0.9;

// Локальная точка -> мировые оси существа (зеркало по face, масштаб).
Vec2 monsterPt(Vec2 base, double face, double scale, double x, double y) {
  return base + Vec2{face * x * scale, y * scale};
}

// Эллипс в локальных осях с равномерным заполнением по площади.
Vec2 disc(Rng& rng, double rx, double ry) {
  double a = rng.f01() * kTau;
  double r = std::sqrt(rng.f01());
  return Vec2{std::cos(a) * r * rx, std::sin(a) * r * ry};
}

}  // namespace

void AtomicMonster::reset(Vec2 p, double monsterScale, std::uint64_t seed) {
  pos = p;
  scale = monsterScale;
  breath = 0.0;
  recoil = 0.0;
  flash = 0.0;
  hitCount = 0;
  mesh = AtomicMesh{};
  mesh.rng = Rng(seed);
  mesh.nodeCount = N_COUNT;
  layoutNodes(0.0);
  buildBody();
}

// Кости: таз у земли, горбатая грудь, голова в плечах, длинные руки и ноги.
void AtomicMonster::layoutNodes(double time) {
  double s = scale, f = face;
  double br = std::sin(time * 1.5 + breath) * 4.0 * s;
  double hunch = recoil * 0.22;                  // отшатнулся назад
  double lean = -f * hunch;                      // наклон корпуса
  Vec2 base = pos + Vec2{f * recoil * 26.0 * s, 0.0};
  mesh.nodes[N_PELVIS] = MeshNode{monsterPt(base, f, s, 0.0, -70.0), 0.0};
  mesh.nodes[N_CHEST] = MeshNode{
      monsterPt(base, f, s, 6.0 + lean * 60.0, -136.0 - br), 0.0};
  mesh.nodes[N_HEAD] = MeshNode{
      monsterPt(base, f, s, 34.0 + lean * 90.0, -158.0 - br), 0.0};
  mesh.nodes[N_SHOULDER_L] = MeshNode{
      monsterPt(base, f, s, -30.0 + lean * 50.0, -128.0 - br), 0.0};
  mesh.nodes[N_SHOULDER_R] = MeshNode{
      monsterPt(base, f, s, 44.0 + lean * 60.0, -124.0 - br), 0.0};
  double armL = std::sin(time * 1.3 + 1.0) * 6.0 * s;
  double armR = std::sin(time * 1.3 + 2.4) * 6.0 * s;
  mesh.nodes[N_ARM_L] = MeshNode{
      monsterPt(base, f, s, -48.0, -58.0 + armL), 0.0};
  mesh.nodes[N_ARM_R] = MeshNode{
      monsterPt(base, f, s, 72.0 + lean * 30.0, -50.0 + armR), 0.0};
  mesh.nodes[N_FOOT_L] = MeshNode{monsterPt(base, f, s, -30.0, 0.0), 0.0};
  mesh.nodes[N_FOOT_R] = MeshNode{monsterPt(base, f, s, 32.0, 0.0), 0.0};
}

// Плоть: плотный торс, горб, голова в плечах, тяжёлые руки и короткие ноги.
void AtomicMonster::buildBody() {
  Rng& rng = mesh.rng;
  auto puff = [&](int node, int n, double rx, double ry, Vec2 c) {
    for (int i = 0; i < n; ++i) {
      Vec2 off = disc(rng, rx, ry);
      mesh.addBody(node, off + c, matCore);
    }
  };
  puff(N_CHEST, 54, 44.0, 34.0, Vec2{0.0, 6.0});
  puff(N_PELVIS, 30, 34.0, 20.0, Vec2{0.0, -8.0});
  puff(N_HEAD, 22, 22.0, 18.0, Vec2{0.0, -4.0});
  puff(N_SHOULDER_L, 16, 18.0, 16.0, Vec2{0.0, 0.0});
  puff(N_SHOULDER_R, 16, 18.0, 16.0, Vec2{0.0, 0.0});
  for (int i = 0; i < 18; ++i)
    mesh.addBody(N_ARM_L, Vec2{rng.range(-12.0, 12.0),
                               rng.range(-46.0, 34.0)}, matCore);
  for (int i = 0; i < 18; ++i)
    mesh.addBody(N_ARM_R, Vec2{rng.range(-12.0, 12.0),
                               rng.range(-46.0, 34.0)}, matCore);
  for (int i = 0; i < 13; ++i)
    mesh.addBody(N_FOOT_L, Vec2{rng.range(-16.0, 16.0),
                                rng.range(-34.0, -4.0)}, matCore);
  for (int i = 0; i < 13; ++i)
    mesh.addBody(N_FOOT_R, Vec2{rng.range(-16.0, 16.0),
                                rng.range(-34.0, -4.0)}, matCore);
  // Угли ауры: вокруг груди, горба, головы и рук.
  const int nodes[5] = {N_CHEST, N_HEAD, N_SHOULDER_L, N_SHOULDER_R, N_ARM_R};
  for (int i = 0; i < kAuraAtoms; ++i)
    mesh.addAura(nodes[i % 5], matAura);
  // Масштаб: локальные смещения уже в единицах существа.
  for (Atom& a : mesh.atoms) a.anchorOffset = a.anchorOffset * 1.0;
  mesh.snapAll();
}

void AtomicMonster::applyHit(Vec2 hitPoint, Vec2 dir, double force) {
  Vec2 d = norm(dir);
  if (len(d) < 0.5) d = Vec2{-face, 0.0};
  recoil = clampd(recoil + 0.45 + force * 0.0016, 0.0, 1.0);
  flash = clampd(flash + 0.55 + force * 0.0030, 0.0, 1.0);
  ++hitCount;
  Vec2 center = hitPoint;
  mesh.blast(center, 120.0 * scale, d, force * 0.85);
}

void AtomicMonster::step(double dt, const Wind& wind, double time) {
  dt = clampd(dt, 0.0001, 0.05);
  recoil = clampd(recoil - dt * kRecoilDecay * (0.25 + recoil), 0.0, 1.0);
  flash = clampd(flash - dt * kFlashDecay * (0.35 + (1.0 - flash)), 0.0, 1.0);
  layoutNodes(time);
  mesh.step(dt, wind, time, flash * kFlashWeaken);
}

}  // namespace phys // end
