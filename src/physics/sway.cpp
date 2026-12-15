// sway.cpp — интегрирование пружины качания: k=40, демпфер 6, ветровой момент.
#include "sway.hpp"

#include <cmath>

namespace phys {

Sway::Item& Sway::ensure(int id) {
  for (auto& it : items)
    if (it.id == id) return it;
  items.push_back(Item{id, 0.f, 0.f});
  return items.back();
}

void Sway::impulse(int id, float dir, float amp) {
  Item& it = ensure(id);
  it.omega += dir * amp;
}

void Sway::update(float dt, float windMoment) {
  if (dt <= 0.f) return;
  for (auto& it : items) {
    float acc = -k * it.angle - damp * it.omega + windMoment;
    it.omega += acc * dt;
    it.angle += it.omega * dt;
    if (it.angle > 0.9f) it.angle = 0.9f;
    if (it.angle < -0.9f) it.angle = -0.9f;
  }
}

float Sway::angle(int id) const {
  for (const auto& it : items)
    if (it.id == id) return it.angle;
  return 0.f;
}

}  // namespace phys end
