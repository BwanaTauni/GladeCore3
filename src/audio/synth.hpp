#pragma once
// synth.hpp — процедурный звук: короткие PCM-волны из чисел, без файлов.
#include <cstdint>
#include <vector>

namespace snd {

struct Clip {
  int rate = 22050;
  std::vector<std::int16_t> pcm;
  float volume = 0.5f;
  float dur() const {
    return rate > 0 ? static_cast<float>(pcm.size()) / static_cast<float>(rate)
                    : 0.f;
  }
};

enum class Sfx {
  CHOP = 0,
  FALL,
  PICKUP,
  PLACE,
  CRAFT,
  DENY,
  STEP,
  EQUIP
};

// Синтез клипов по номерам волн и шумовому зерну (детерминированно).
Clip synthChop(std::uint32_t seed);
Clip synthFall(std::uint32_t seed);
Clip synthPickup();
Clip synthPlace();
Clip synthCraft();
Clip synthDeny();
Clip synthStep(std::uint32_t seed);
Clip synthEquip();

// Простой буфер шагов: какие звуки проиграть на тике (без аудиоустройства).
struct SoundLog {
  int chop = 0;
  int fall = 0;
  int pickup = 0;
  int place = 0;
  int craft = 0;
  int deny = 0;
  int equip = 0;
  int step = 0;
  int total() const {
    return chop + fall + pickup + place + craft + deny + equip + step;
  }
};

}  // namespace snd // end
