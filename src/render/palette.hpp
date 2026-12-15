#pragma once
// palette.hpp — единственный источник цветов GladeCore (раздел 4.2 брифа).
#include "gfx.hpp"

namespace pal {

using gfx::Col;
using gfx::rgb;

// --- чернила и служебные -------------------------------------------------
constexpr Col kInk = rgb(0x0e, 0x0c, 0x10);
constexpr Col kShadowMul = rgb(0x10, 0x14, 0x20);

// --- трава G0..G5 --------------------------------------------------------
constexpr Col kGrass0 = rgb(0x1e, 0x3a, 0x2f);
constexpr Col kGrass1 = rgb(0x2a, 0x52, 0x38);
constexpr Col kGrass2 = rgb(0x37, 0x70, 0x3f);
constexpr Col kGrass3 = rgb(0x4a, 0x8f, 0x45);
constexpr Col kGrass4 = rgb(0x63, 0xab, 0x4e);
constexpr Col kGrass5 = rgb(0x8c, 0xc9, 0x5e);
constexpr Col kGrass[6] = {kGrass0, kGrass1, kGrass2,
                           kGrass3, kGrass4, kGrass5};

// --- листва L0..L5 -------------------------------------------------------
constexpr Col kLeaf0 = rgb(0x17, 0x33, 0x2a);
constexpr Col kLeaf1 = rgb(0x21, 0x49, 0x2f);
constexpr Col kLeaf2 = rgb(0x2f, 0x62, 0x38);
constexpr Col kLeaf3 = rgb(0x3f, 0x7f, 0x3d);
constexpr Col kLeaf4 = rgb(0x57, 0x9e, 0x46);
constexpr Col kLeaf5 = rgb(0x7d, 0xbd, 0x55);
constexpr Col kLeaf[6] = {kLeaf0, kLeaf1, kLeaf2, kLeaf3, kLeaf4, kLeaf5};

// --- дерево W0..W5 -------------------------------------------------------
constexpr Col kWood0 = rgb(0x2e, 0x1e, 0x14);
constexpr Col kWood1 = rgb(0x3a, 0x26, 0x18);
constexpr Col kWood2 = rgb(0x57, 0x39, 0x23);
constexpr Col kWood3 = rgb(0x75, 0x50, 0x2f);
constexpr Col kWood4 = rgb(0x94, 0x69, 0x3d);
constexpr Col kWood5 = rgb(0xb5, 0x8a, 0x55);
constexpr Col kWood[6] = {kWood0, kWood1, kWood2, kWood3, kWood4, kWood5};

// --- земля S0..S4 --------------------------------------------------------
constexpr Col kSoil0 = rgb(0x43, 0x36, 0x2c);
constexpr Col kSoil1 = rgb(0x4a, 0x3b, 0x31);
constexpr Col kSoil2 = rgb(0x6b, 0x56, 0x46);
constexpr Col kSoil3 = rgb(0x8a, 0x76, 0x62);
constexpr Col kSoil4 = rgb(0xa8, 0x9b, 0x86);
constexpr Col kSoil[5] = {kSoil0, kSoil1, kSoil2, kSoil3, kSoil4};

// --- кожа, волосы, ткань, лён --------------------------------------------
constexpr Col kSkin0 = rgb(0xa0, 0x6a, 0x48);
constexpr Col kSkin1 = rgb(0xc9, 0x8f, 0x66);
constexpr Col kSkin2 = rgb(0xe8, 0xb5, 0x8a);
constexpr Col kHair0 = rgb(0x2a, 0x1c, 0x16);
constexpr Col kHair1 = rgb(0x3e, 0x2a, 0x20);
constexpr Col kHair2 = rgb(0x5b, 0x3d, 0x2b);
constexpr Col kCloth0 = rgb(0x7a, 0x2e, 0x2e);
constexpr Col kCloth1 = rgb(0xa3, 0x4a, 0x3c);
constexpr Col kCloth2 = rgb(0xc9, 0x6f, 0x52);
constexpr Col kLinen0 = rgb(0x9c, 0x8f, 0x74);
constexpr Col kLinen1 = rgb(0xcf, 0xc3, 0xa8);

// --- медь и янтарь -------------------------------------------------------
constexpr Col kCopper0 = rgb(0x8a, 0x4a, 0x2b);
constexpr Col kCopper1 = rgb(0xc9, 0x79, 0x3f);
constexpr Col kCopper2 = rgb(0xf0, 0xa8, 0x60);
constexpr Col kAmber0 = rgb(0xd9, 0x8a, 0x2b);
constexpr Col kAmber1 = rgb(0xff, 0xcf, 0x6e);

// --- интерфейс -----------------------------------------------------------
constexpr Col kUiBg = rgb(0x24, 0x1f, 0x1c);
constexpr Col kUiFrame = rgb(0x6b, 0x5a, 0x45);
constexpr Col kUiAccent = rgb(0xd9, 0xa4, 0x41);
constexpr Col kUiText = rgb(0xe8, 0xd7, 0xb0);
constexpr Col kUiDim = rgb(0x9b, 0x8a, 0x72);
constexpr Col kUiBad = rgb(0xc9, 0x50, 0x3f);
constexpr Col kUiGood = rgb(0x8c, 0xc9, 0x5e);
constexpr Col kUiShade = rgb(0x00, 0x00, 0x00, 110);

// --- свечение ------------------------------------------------------------
constexpr Col kGlowWarm = rgb(0xff, 0xd9, 0x8a);
constexpr Col kGlowCold = rgb(0x9f, 0xc4, 0xff);
constexpr Col kGlowFly = rgb(0xd8, 0xff, 0x7a);
constexpr Col kLampWarm = rgb(0xff, 0xd9, 0x8a);
constexpr Col kMoonGlow = rgb(0x45, 0x55, 0x85);

// --- небо и сутки: ключевые кадры освещения (таблица 3.6) ---------------
constexpr Col kSkyDawn = rgb(0x8c, 0x64, 0x60);
constexpr Col kSkyDusk = rgb(0x8a, 0x55, 0x4a);
constexpr Col kSkyNight = rgb(0x20, 0x24, 0x42);
constexpr Col kLightDawnAmb = rgb(0x8c, 0x80, 0x99);
constexpr Col kLightDawnSun = rgb(0xff, 0x99, 0x66);
constexpr Col kLightDayAmb = rgb(0xf2, 0xed, 0xdb);
constexpr Col kLightDaySun = rgb(0xff, 0xeb, 0xb8);
constexpr Col kLightDuskAmb = rgb(0x8c, 0x73, 0x80);
constexpr Col kLightDuskSun = rgb(0xff, 0x8c, 0x4d);
constexpr Col kLightNightAmb = rgb(0x33, 0x3d, 0x6b);
constexpr Col kLightNightSun = rgb(0x73, 0x8c, 0xd9);

}  // namespace pal
