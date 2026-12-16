#pragma once
// materials.hpp — единая таблица материалов песочницы: герой, трава, дерево, монстр.
// Пресет задаёт пружину, ветер, время жизни, разброс размера и прозрачности.
#include <cstdint>

namespace phys {

enum RoleTag : std::uint8_t {
  RoleCoreSilhouette = 0,  // плотный силуэт духа
  RoleHeadFlame = 1,       // пламя головы
  RoleMistWisp = 2,        // дымный хвост и клочья
  RoleEnergyTrail = 3,     // след удара у кисти
  RoleGrassBlade = 4,      // лезвия травы
  RoleTreeWood = 5,        // ствол и ветви дерева
  RoleTreeLeaf = 6,        // листва и опавшие листья
  RoleMonsterCore = 7,     // тёмная плоть монстра
  RoleMonsterAura = 8      // угли и искры монстра
};

struct MaterialPreset {
  double stiffness = 200.0;      // пружина к кости, 1/с^2
  double damping = 14.0;         // вязкое трение, 1/с
  double mass = 1.0;             // масса: делит импульсы и силу пружины
  double windSensitivity = 0.0;  // отклик на ветер
  double buoyancy = 0.0;         // тяга вверх, ед/с^2
  double turbulence = 0.0;       // сила вихревых завихрений
  double minLife = 0.0;          // 0 — вечный атом скелета; >0 — мигающий
  double maxLife = 0.0;
  double minSize = 1.4;          // размер пикселя 1.0..5.0
  double maxSize = 4.6;
  double minAlpha = 0.7;
  double maxAlpha = 1.0;
  std::uint8_t roleTag = RoleCoreSilhouette;
};

// Плотный силуэт духа: жёсткая пружина, малый отклик на ветер.
inline MaterialPreset presetSpiritCore() {
  MaterialPreset m;
  m.stiffness = 210.0; m.damping = 13.0; m.mass = 1.0;
  m.windSensitivity = 0.22; m.buoyancy = 0.0; m.turbulence = 0.5;
  m.minSize = 2.2; m.maxSize = 4.6;
  m.minAlpha = 0.78; m.maxAlpha = 1.0;
  m.roleTag = RoleCoreSilhouette;
  return m;
}

// Ядро пламени головы: мягче духа, тёплый ободок, всегда горит.
inline MaterialPreset presetHeadCore() {
  MaterialPreset m;
  m.stiffness = 140.0; m.damping = 11.0; m.mass = 1.0;
  m.windSensitivity = 0.3; m.buoyancy = 0.0; m.turbulence = 0.6;
  m.minSize = 2.4; m.maxSize = 4.8;
  m.minAlpha = 0.85; m.maxAlpha = 1.0;
  m.roleTag = RoleHeadFlame;
  return m;
}

// Языки пламени: мигающие, всплывают вверх, живут меньше секунды.
inline MaterialPreset presetHeadFlame() {
  MaterialPreset m;
  m.stiffness = 18.0; m.damping = 3.0; m.mass = 0.35;
  m.windSensitivity = 1.2; m.buoyancy = 180.0; m.turbulence = 2.4;
  m.minLife = 0.45; m.maxLife = 1.35;
  m.minSize = 1.4; m.maxSize = 4.8;
  m.minAlpha = 0.45; m.maxAlpha = 1.0;
  m.roleTag = RoleHeadFlame;
  return m;
}

// Дымные клочья хвоста: лёгкие, полупрозрачные, тянутся вверх и по ветру.
inline MaterialPreset presetMistWisp() {
  MaterialPreset m;
  m.stiffness = 9.0; m.damping = 2.4; m.mass = 0.22;
  m.windSensitivity = 1.6; m.buoyancy = 110.0; m.turbulence = 2.0;
  m.minLife = 0.9; m.maxLife = 2.6;
  m.minSize = 1.0; m.maxSize = 3.0;
  m.minAlpha = 0.15; m.maxAlpha = 0.55;
  m.roleTag = RoleMistWisp;
  return m;
}

// Искры удара: короткая жизнь, яркий след у кисти.
inline MaterialPreset presetEnergyTrail() {
  MaterialPreset m;
  m.stiffness = 20.0; m.damping = 4.5; m.mass = 0.3;
  m.windSensitivity = 0.6; m.buoyancy = 40.0; m.turbulence = 1.4;
  m.minLife = 0.22; m.maxLife = 0.6;
  m.minSize = 1.4; m.maxSize = 3.4;
  m.minAlpha = 0.35; m.maxAlpha = 0.85;
  m.roleTag = RoleEnergyTrail;
  return m;
}

// Лезвие травы: сидит на кости-лезвии, слегка дрожит на ветру.
inline MaterialPreset presetGrassBlade() {
  MaterialPreset m;
  m.stiffness = 240.0; m.damping = 15.0; m.mass = 0.35;
  m.windSensitivity = 0.8; m.buoyancy = 0.0; m.turbulence = 0.4;
  m.minSize = 1.6; m.maxSize = 3.2;
  m.minAlpha = 0.7; m.maxAlpha = 1.0;
  m.roleTag = RoleGrassBlade;
  return m;
}

// Древесина ствола: тяжёлая, почти не откликается на ветер.
inline MaterialPreset presetTreeWood() {
  MaterialPreset m;
  m.stiffness = 230.0; m.damping = 17.0; m.mass = 2.2;
  m.windSensitivity = 0.4; m.buoyancy = 0.0; m.turbulence = 0.25;
  m.minSize = 2.6; m.maxSize = 4.8;
  m.minAlpha = 0.88; m.maxAlpha = 1.0;
  m.roleTag = RoleTreeWood;
  return m;
}

// Листва на ветвях: мягкая пружина, сильно шумит и колышется на ветру.
inline MaterialPreset presetTreeLeaf() {
  MaterialPreset m;
  m.stiffness = 26.0; m.damping = 3.2; m.mass = 0.5;
  m.windSensitivity = 2.2; m.buoyancy = 0.0; m.turbulence = 2.2;
  m.minSize = 2.0; m.maxSize = 4.2;
  m.minAlpha = 0.65; m.maxAlpha = 1.0;
  m.roleTag = RoleTreeLeaf;
  return m;
}

// Опавший лист: без пружины, падает на землю, потом рождается заново.
inline MaterialPreset presetTreeLeafShed() {
  MaterialPreset m;
  m.stiffness = 0.0; m.damping = 0.8; m.mass = 0.25;
  m.windSensitivity = 2.4; m.buoyancy = 0.0; m.turbulence = 2.2;
  m.minLife = 1.6; m.maxLife = 3.2;
  m.minSize = 1.8; m.maxSize = 3.6;
  m.minAlpha = 0.6; m.maxAlpha = 0.95;
  m.mass = 0.25;
  m.roleTag = RoleTreeLeaf;
  return m;
}

// Тёмная плоть монстра: тяжёлая и жёсткая.
inline MaterialPreset presetMonsterCore() {
  MaterialPreset m;
  m.stiffness = 190.0; m.damping = 14.0; m.mass = 1.8;
  m.windSensitivity = 0.18; m.buoyancy = 0.0; m.turbulence = 0.4;
  m.minSize = 2.6; m.maxSize = 5.0;
  m.minAlpha = 0.85; m.maxAlpha = 1.0;
  m.roleTag = RoleMonsterCore;
  return m;
}

// Угли и искры монстра: мигающие, всплывают над тушей.
inline MaterialPreset presetMonsterAura() {
  MaterialPreset m;
  m.stiffness = 10.0; m.damping = 2.6; m.mass = 0.3;
  m.windSensitivity = 1.2; m.buoyancy = 150.0; m.turbulence = 2.4;
  m.minLife = 0.5; m.maxLife = 1.5;
  m.minSize = 1.2; m.maxSize = 3.4;
  m.minAlpha = 0.2; m.maxAlpha = 0.7;
  m.roleTag = RoleMonsterAura;
  return m;
}

}  // namespace phys // end
