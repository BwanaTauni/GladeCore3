// events.cpp — имена событий для протокола и отчётов.
#include "events.hpp"

namespace core {

const char* evName(Ev e) {
  switch (e) {
    case Ev::SWING_START: return "SWING_START";
    case Ev::CHOP_HIT: return "CHOP_HIT";
    case Ev::TREE_FALL_START: return "TREE_FALL_START";
    case Ev::TREE_LAND: return "TREE_LAND";
    case Ev::DROP_SPAWN: return "DROP_SPAWN";
    case Ev::PICKUP: return "PICKUP";
    case Ev::PLACE_OK: return "PLACE_OK";
    case Ev::CRAFT_OK: return "CRAFT_OK";
    case Ev::EQUIP: return "EQUIP";
    case Ev::DENY: return "DENY";
    case Ev::STUMP_REMOVED: return "STUMP_REMOVED";
  }
  return "?";
}

}  // namespace core end
