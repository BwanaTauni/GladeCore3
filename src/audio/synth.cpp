// synth.cpp — синтез волн: затухающие синусы, квадраты и шум для восьми звуков.
#include "synth.hpp"

#include <cmath>

namespace snd {

namespace {

constexpr int kRate = 22050;
constexpr float kPi = 3.14159265f;

std::uint32_t lcg(std::uint32_t& s) {
  s = s * 1664525u + 1013904223u;
  return s;
}

float noise(std::uint32_t& s) {
  lcg(s);
  return static_cast<float>(static_cast<int>(s >> 8) % 2001 - 1000) / 1000.f;
}

void addTone(Clip& c, float f0, float f1, float dur, float amp,
             bool square) {
  int n = static_cast<int>(dur * static_cast<float>(kRate));
  float phase = 0.f;
  for (int i = 0; i < n; ++i) {
    float t = static_cast<float>(i) / static_cast<float>(n);
    float f = f0 + (f1 - f0) * t;
    phase += f * kPi * 2.f / static_cast<float>(kRate);
    float s = square ? (std::sin(phase) >= 0.f ? 1.f : -1.f) : std::sin(phase);
    float env = (1.f - t) * (1.f - t);
    float v = s * env * amp * 32767.f * c.volume;
    if (i < static_cast<int>(c.pcm.size()))
      c.pcm[static_cast<std::size_t>(i)] += static_cast<std::int16_t>(v);
  }
}

void addNoise(Clip& c, std::uint32_t seed, float dur, float amp, float sweep) {
  int n = static_cast<int>(dur * static_cast<float>(kRate));
  std::uint32_t s = seed | 1u;
  float lp = 0.f;
  for (int i = 0; i < n; ++i) {
    float t = static_cast<float>(i) / static_cast<float>(n);
    float k = 1.f - sweep * t;
    lp += (noise(s) - lp) * (k < 0.02f ? 0.02f : k);
    float env = (1.f - t);
    float v = lp * env * amp * 32767.f * c.volume;
    if (i < static_cast<int>(c.pcm.size()))
      c.pcm[static_cast<std::size_t>(i)] += static_cast<std::int16_t>(v);
  }
}

Clip makeClip(float dur, float vol) {
  Clip c;
  c.rate = kRate;
  c.volume = vol;
  c.pcm.assign(static_cast<std::size_t>(dur * static_cast<float>(kRate) + 1), 0);
  return c;
}

void clampClip(Clip& c, int peak) {
  for (auto& s : c.pcm) {
    int v = s;
    if (v > peak) v = peak;
    if (v < -peak) v = -peak;
    s = static_cast<std::int16_t>(v);
  }
}

}  // namespace

Clip synthChop(std::uint32_t seed) {
  Clip c = makeClip(0.11f, 0.6f);
  addNoise(c, seed * 7u + 13u, 0.11f, 0.5f, 0.75f);
  addTone(c, 190.f, 90.f, 0.09f, 0.45f, false);
  clampClip(c, 26000);
  return c;
}

Clip synthFall(std::uint32_t seed) {
  Clip c = makeClip(0.32f, 0.6f);
  addNoise(c, seed * 13u + 5u, 0.30f, 0.55f, 0.9f);
  addTone(c, 110.f, 48.f, 0.32f, 0.5f, false);
  clampClip(c, 26000);
  return c;
}

Clip synthPickup() {
  Clip c = makeClip(0.10f, 0.5f);
  addTone(c, 660.f, 990.f, 0.09f, 0.45f, false);
  addTone(c, 1320.f, 1320.f, 0.05f, 0.2f, false);
  clampClip(c, 22000);
  return c;
}

Clip synthPlace() {
  Clip c = makeClip(0.14f, 0.6f);
  addTone(c, 150.f, 70.f, 0.13f, 0.6f, false);
  addNoise(c, 991u, 0.07f, 0.35f, 0.8f);
  clampClip(c, 24000);
  return c;
}

Clip synthCraft() {
  Clip c = makeClip(0.24f, 0.5f);
  addTone(c, 440.f, 440.f, 0.08f, 0.4f, true);
  addTone(c, 660.f, 660.f, 0.10f, 0.35f, true);
  addTone(c, 880.f, 880.f, 0.12f, 0.3f, false);
  clampClip(c, 20000);
  return c;
}

Clip synthDeny() {
  Clip c = makeClip(0.16f, 0.45f);
  addTone(c, 220.f, 150.f, 0.15f, 0.5f, true);
  clampClip(c, 16000);
  return c;
}

Clip synthStep(std::uint32_t seed) {
  Clip c = makeClip(0.05f, 0.35f);
  addNoise(c, seed * 3u + 1u, 0.05f, 0.5f, 0.85f);
  clampClip(c, 12000);
  return c;
}

Clip synthEquip() {
  Clip c = makeClip(0.12f, 0.45f);
  addTone(c, 520.f, 780.f, 0.10f, 0.4f, false);
  clampClip(c, 18000);
  return c;
}

}  // namespace snd end
