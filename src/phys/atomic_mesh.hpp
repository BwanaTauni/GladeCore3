#pragma once
// atomic_mesh.hpp — общая костяная сетка для крупных существ: узлы-кости,
// пружинные атомы плоти (вечные) и мигающие атомы ауры (рождаются и гаснут).
#include <array>
#include <cstdint>
#include <vector>

#include "atom_world.hpp"
#include "materials.hpp"
#include "math2d.hpp"

namespace phys {

// Узел сетки: позиция кости и угол её локальных осей.
struct MeshNode {
  Vec2 pos{0.0, 0.0};
  double angle = 0.0;
};

class AtomicMesh {
 public:
  static constexpr int kMaxNodes = 32;
  std::vector<Atom> atoms;   // плоть: вечные пружинные атомы
  std::vector<Atom> aura;    // мигающие атомы вокруг тела
  MeshNode nodes[kMaxNodes];
  int nodeCount = 0;
  Rng rng{777ull};

  // Добавить атом плоти в локальных осях узла.
  Atom& addBody(int node, Vec2 local, const MaterialPreset& mat);
  // Добавить мигающий атом ауры; якорь — узел + смещение.
  void addAura(int node, const MaterialPreset& mat);
  // Шаг: аура дышит и гаснет, плоть тянется к костям (слабее при вспышке).
  void step(double dt, const Wind& wind, double time, double flash);
  // Ударная волна по плоти и ауре.
  void blast(Vec2 center, double radius, Vec2 dir, double force);
  // Якорь атома: узел + поворот локального смещения.
  Vec2 anchorOf(const Atom& a) const;
  // Сбросить все атомы к якорям (старт сцены).
  void snapAll();
};

}  // namespace phys // end
