#pragma once
// events.hpp — события шага симуляции: кольцевая очередь на тик (<=64 записей).
#include <cstddef>

namespace core {

enum class Ev {
  SWING_START,
  CHOP_HIT,
  TREE_FALL_START,
  TREE_LAND,
  DROP_SPAWN,
  PICKUP,
  PLACE_OK,
  CRAFT_OK,
  EQUIP,
  DENY,
  STUMP_REMOVED
};

const char* evName(Ev e);

struct EvRec {
  Ev type = Ev::SWING_START;
  float x = 0.f;
  float y = 0.f;
  float a = 0.f;
  int id = 0;
};

struct EventQueue {
  static const int kCap = 64;
  EvRec recs[kCap];
  int head = 0;
  int count = 0;

  void clear() {
    head = 0;
    count = 0;
  }
  bool full() const { return count >= kCap; }
  void push(const EvRec& r) {
    if (full()) return;
    recs[(head + count) % kCap] = r;
    ++count;
  }
  void push(Ev t, float x, float y, float a = 0.f, int id = 0) {
    EvRec r;
    r.type = t;
    r.x = x;
    r.y = y;
    r.a = a;
    r.id = id;
    push(r);
  }
  const EvRec& at(int i) const { return recs[(head + i) % kCap]; }
};

}  // namespace core // end
