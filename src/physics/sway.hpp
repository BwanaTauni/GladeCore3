#pragma once
// sway.hpp — пружина качания деревьев: угол, скорость, импульсы от ударов.
#include <vector>

namespace phys {

struct Sway {
  struct Item {
    int id = 0;
    float angle = 0.f;
    float omega = 0.f;
  };
  std::vector<Item> items;
  float k = 40.f;
  float damp = 6.f;

  Item& ensure(int id);
  void impulse(int id, float dir, float amp);
  void update(float dt, float windMoment);
  float angle(int id) const;
  void clear() { items.clear(); }
};

}  // namespace phys // end
