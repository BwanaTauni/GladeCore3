#pragma once
// grass_field.hpp — поле травы песочницы: 180 многозвенных пружинных лезвий,
// гнутся от ветра, приминаются под ступнёй и от ударной волны.
#include <array>
#include <cstdint>

#include "materials.hpp"
#include "math2d.hpp"

namespace phys {

struct Wind;

struct GrassBlade {
  double x = 0.0;       // корень на земле
  double y = 0.0;
  double height = 36.0; // высота лезвия в единицах
  double lean = 0.0;    // наклон, рад: + вправо
  double leanVel = 0.0;
  double phase = 0.0;   // фаза колыхания
  double crush = 0.0;   // 0..1 примятость ступнёй
  double crushDir = 1.0;
};

class GrassField {
 public:
  static constexpr int kBlades = 180;
  static constexpr int kSegs = 3;  // сегментов у лезвия (вершины 0..3)
  std::array<GrassBlade, kBlades> blades;
  int count = 0;
  MaterialPreset mat = presetGrassBlade();

  // Посеять поле: случайные корни в полосе [x0; x1], высоты из пресета.
  void build(Rng& rng, double x0, double x1, double y, double scale);
  // Примять лезвия вокруг x: ступня давит в сторону dirX.
  void crushAt(double x, double radius, double dirX, double strength);
  // Ударная волна: толчок наклона по радиусу от центра.
  void blast(Vec2 center, double radius, Vec2 dir, double force);
  // Шаг пружин наклона: ветер, порыв, примятость.
  void step(double dt, const Wind& wind, double time);
  // Точка лезвия: seg 0 — корень, kSegs — кончик.
  Vec2 pointOf(int i, int seg) const;
  // Кончик лезвия (для отладочного экспорта).
  Vec2 tipOf(int i) const;
};

}  // namespace phys // end
