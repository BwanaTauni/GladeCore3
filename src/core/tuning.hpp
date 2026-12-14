#pragma once
// tuning.hpp — все числа баланса из data/tuning.json (в коде чисел баланса нет).
#include <string>

#include "status.hpp"

namespace core {

struct Tuning {
  float playerSpeed = 95.f;
  float playerRadius = 5.f;
  float reachCenter = 34.f;

  float swingFrac = 0.45f;
  int bareDamage = 2;
  int baseIntervalMs = 900;
  int swingMs = 260;

  float magnetRadius = 28.f;
  float magnetDelayS = 0.35f;
  float magnetSpeed = 260.f;
  float pickupRadius = 7.f;
  int maxEntities = 64;

  int snap = 8;
  float ghostFollowSpeed = 1200.f;

  int bagCols = 8;
  int bagRows = 3;
  int hotbar = 9;

  float dayLengthS = 240.f;
  float startHour = 9.5f;

  int grassCount = 4200;
  float grassQuality = 1.f;

  int maxParticles = 2048;

  float cameraFollowS = 10.f;
  float cameraOffsetUp = 12.f;

  int internalW = 640;
  int internalH = 360;
  int windowW = 1280;
  int windowH = 720;

  int bagSlots() const { return bagCols * bagRows; }
  int totalSlots() const { return bagCols * bagRows + hotbar; }
  Status load(const std::string& tuningPath);
};

}  // namespace core
