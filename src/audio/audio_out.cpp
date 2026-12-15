// audio_out.cpp — звук в игре: в raylib-сборке играем тонами AudioStream,
// в сборке без аудиоустройства (--no-audio) звук просто не выводится.
#include "audio_out.hpp"

#include <cmath>

#ifdef GLADE_AUDIO_RAYLIB
#include <raylib.h>
#endif

namespace snd {

namespace {

#ifdef GLADE_AUDIO_RAYLIB
constexpr int kStreamRate = 22050;
AudioStream gStream{};
bool gStreamReady = false;
float gPhase = 0.f;
float gFreq = 0.f;
float gGain = 0.f;
float gEnv = 0.f;
int gRemain = 0;
int gRemainTotal = 0;

void streamCallback(void* buffer, unsigned int frames) {
  float* out = static_cast<float*>(buffer);
  const float dt = 1.f / static_cast<float>(kStreamRate);
  for (unsigned int i = 0; i < frames; ++i) {
    float s = 0.f;
    if (gRemain > 0) {
      gPhase += gFreq * 6.2831853f * dt;
      int total = gRemainTotal > 0 ? gRemainTotal : 1;
      float k = static_cast<float>(gRemain) / static_cast<float>(total);
      s = std::sin(gPhase) * gGain * k * k;
      --gRemain;
    }
    out[i] = s;
  }
}

void fireTone(float freq, float gain, float dur) {
  gFreq = freq;
  gGain = gain;
  gPhase = 0.f;
  gRemainTotal = static_cast<int>(dur * static_cast<float>(kStreamRate));
  gRemain = gRemainTotal;
}
#else
void fireTone(float freq, float gain, float dur) {
  (void)freq;
  (void)gain;
  (void)dur;
}
#endif

}  // namespace

bool AudioOut::init() {
#ifdef GLADE_AUDIO_RAYLIB
  InitAudioDevice();
  if (!IsAudioDeviceReady()) return false;
  gStream = LoadAudioStream(static_cast<unsigned int>(kStreamRate), 32, 1);
  SetAudioStreamCallback(gStream, streamCallback);
  PlayAudioStream(gStream);
  gStreamReady = true;
  ready = true;
  return true;
#else
  ready = true;
  return false;
#endif
}

void AudioOut::shutdown() {
#ifdef GLADE_AUDIO_RAYLIB
  if (ready && gStreamReady) {
    StopAudioStream(gStream);
    UnloadAudioStream(gStream);
    gStreamReady = false;
  }
  if (IsAudioDeviceReady()) CloseAudioDevice();
#endif
  ready = false;
}

void AudioOut::playClip(Sfx s) {
  switch (s) {
    case Sfx::CHOP: fireTone(150.f, 0.35f, 0.06f); break;
    case Sfx::FALL: fireTone(85.f, 0.45f, 0.22f); break;
    case Sfx::PICKUP: fireTone(880.f, 0.25f, 0.05f); break;
    case Sfx::PLACE: fireTone(120.f, 0.3f, 0.09f); break;
    case Sfx::CRAFT: fireTone(660.f, 0.25f, 0.1f); break;
    case Sfx::DENY: fireTone(180.f, 0.3f, 0.1f); break;
    case Sfx::EQUIP: fireTone(640.f, 0.25f, 0.07f); break;
    case Sfx::STEP: fireTone(90.f, 0.12f, 0.03f); break;
  }
  (void)chopIdx;
}

void AudioOut::playEvents(int chop, int fall, int pickup, int place, int craft,
                          int deny, int equip, int step) {
  for (int i = 0; i < chop; ++i) playClip(Sfx::CHOP);
  for (int i = 0; i < fall; ++i) playClip(Sfx::FALL);
  for (int i = 0; i < pickup; ++i) playClip(Sfx::PICKUP);
  for (int i = 0; i < place; ++i) playClip(Sfx::PLACE);
  for (int i = 0; i < craft; ++i) playClip(Sfx::CRAFT);
  for (int i = 0; i < deny; ++i) playClip(Sfx::DENY);
  for (int i = 0; i < equip; ++i) playClip(Sfx::EQUIP);
  for (int i = 0; i < step; ++i) playClip(Sfx::STEP);
}

}  // namespace snd end
