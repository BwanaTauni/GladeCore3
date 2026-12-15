#pragma once
// rng.hpp — собственный детерминированный ГПСЧ (xorshift64*) и хеши для рисунка.
#include <cstdint>

namespace core {

struct Rng {
  std::uint64_t s;
  explicit Rng(std::uint64_t seed = 88172645463325252ull)
      : s(seed ? seed : 88172645463325252ull) {}
  std::uint32_t next() {
    s ^= s >> 12;
    s ^= s << 25;
    s ^= s >> 27;
    return static_cast<std::uint32_t>((s * 2685821657736338717ull) >> 32);
  }
  float f01() { return static_cast<float>(next() & 0xFFFFFFu) / 16777216.0f; }
  int range(int lo, int hi) {
    if (hi <= lo) return lo;
    return lo + static_cast<int>(next() % static_cast<std::uint32_t>(hi - lo + 1));
  }
  float rangeF(float lo, float hi) { return lo + (hi - lo) * f01(); }
};

inline std::uint32_t hash2(std::uint32_t x, std::uint32_t y, std::uint32_t seed) {
  std::uint32_t h = x * 374761393u + y * 668265263u + seed * 2246822519u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return h ^ (h >> 16);
}

inline float hashF(std::uint32_t x, std::uint32_t y, std::uint32_t seed) {
  return static_cast<float>(hash2(x, y, seed) & 0xFFFFFFu) / 16777216.0f;
}

}  // namespace core
