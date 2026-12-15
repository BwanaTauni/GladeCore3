#pragma once
// audio_out.hpp — вывод звука: в raylib-сборке через AudioStream, иначе без звука.
#include <cstdint>
#include <vector>

#include "synth.hpp"

namespace snd {

struct AudioOut {
  bool ready = false;
  int chopIdx = -1;
  int fallIdx = -1;
  int pickupIdx = -1;
  int placeIdx = -1;
  int craftIdx = -1;
  int denyIdx = -1;
  int equipIdx = -1;
  int stepIdx = -1;
  int backIdx = -1;
  std::vector<float> scratch;

  bool init();
  void shutdown();
  void playClip(Sfx s);
  void playEvents(int chop, int fall, int pickup, int place, int craft,
                  int deny, int equip, int step);
};

}  // namespace snd // end
