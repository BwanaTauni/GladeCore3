// materials.js — единые пресеты материалов (зеркало src/phys/materials.hpp).
// roleTag: 0 ядро-силуэт, 1 пламя головы, 2 дым, 3 искра следа, 4 трава,
// 5 древесина, 6 листва, 7 плоть монстра, 8 аура монстра.
(function (root) {
  'use strict';
  const G = (root.Glade = root.Glade || {});

  const ROLE = {
    CoreSilhouette: 0, HeadFlame: 1, MistWisp: 2, EnergyTrail: 3,
    GrassBlade: 4, TreeWood: 5, TreeLeaf: 6, MonsterCore: 7, MonsterAura: 8
  };

  function preset(o) {
    return Object.assign({
      stiffness: 200.0, damping: 14.0, mass: 1.0,
      windSensitivity: 0.0, buoyancy: 0.0, turbulence: 0.0,
      minLife: 0.0, maxLife: 0.0,
      minSize: 1.4, maxSize: 4.6, minAlpha: 0.7, maxAlpha: 1.0,
      roleTag: ROLE.CoreSilhouette
    }, o);
  }

  const M = {
    spiritCore: preset({ stiffness: 210, damping: 13, mass: 1.0,
      windSensitivity: 0.22, turbulence: 0.5, minSize: 2.2, maxSize: 4.6,
      minAlpha: 0.78, maxAlpha: 1.0, roleTag: ROLE.CoreSilhouette }),
    headCore: preset({ stiffness: 140, damping: 11, mass: 1.0,
      windSensitivity: 0.3, turbulence: 0.6, minSize: 2.4, maxSize: 4.8,
      minAlpha: 0.85, maxAlpha: 1.0, roleTag: ROLE.HeadFlame }),
    headFlame: preset({ stiffness: 18, damping: 3, mass: 0.35,
      windSensitivity: 1.2, buoyancy: 180, turbulence: 2.4,
      minLife: 0.45, maxLife: 1.35, minSize: 1.4, maxSize: 4.8,
      minAlpha: 0.45, maxAlpha: 1.0, roleTag: ROLE.HeadFlame }),
    mistWisp: preset({ stiffness: 9, damping: 2.4, mass: 0.22,
      windSensitivity: 1.6, buoyancy: 110, turbulence: 2.0,
      minLife: 0.9, maxLife: 2.6, minSize: 1.0, maxSize: 3.0,
      minAlpha: 0.15, maxAlpha: 0.55, roleTag: ROLE.MistWisp }),
    energyTrail: preset({ stiffness: 20, damping: 4.5, mass: 0.3,
      windSensitivity: 0.6, buoyancy: 40, turbulence: 1.4,
      minLife: 0.22, maxLife: 0.6, minSize: 1.4, maxSize: 3.4,
      minAlpha: 0.35, maxAlpha: 0.85, roleTag: ROLE.EnergyTrail }),
    grassBlade: preset({ stiffness: 240, damping: 15, mass: 0.35,
      windSensitivity: 0.8, turbulence: 0.4, minSize: 1.6, maxSize: 3.2,
      minAlpha: 0.7, maxAlpha: 1.0, roleTag: ROLE.GrassBlade }),
    treeWood: preset({ stiffness: 230, damping: 17, mass: 2.2,
      windSensitivity: 0.4, turbulence: 0.25, minSize: 2.6, maxSize: 4.8,
      minAlpha: 0.88, maxAlpha: 1.0, roleTag: ROLE.TreeWood }),
    treeLeaf: preset({ stiffness: 26, damping: 3.2, mass: 0.5,
      windSensitivity: 2.2, turbulence: 2.2, minSize: 2.0, maxSize: 4.2,
      minAlpha: 0.65, maxAlpha: 1.0, roleTag: ROLE.TreeLeaf }),
    monsterCore: preset({ stiffness: 190, damping: 14, mass: 1.8,
      windSensitivity: 0.18, turbulence: 0.4, minSize: 2.6, maxSize: 5.0,
      minAlpha: 0.85, maxAlpha: 1.0, roleTag: ROLE.MonsterCore }),
    monsterAura: preset({ stiffness: 10, damping: 2.6, mass: 0.3,
      windSensitivity: 1.2, buoyancy: 150, turbulence: 2.4,
      minLife: 0.5, maxLife: 1.5, minSize: 1.2, maxSize: 3.4,
      minAlpha: 0.2, maxAlpha: 0.7, roleTag: ROLE.MonsterAura })
  };

  // Цвета ролей и материалов для отрисовки.
  const COLORS = {
    0: [186, 214, 255],   // ядро духа: холодный белый
    1: [255, 176, 72],    // пламя головы
    2: [150, 170, 205],   // дым
    3: [120, 224, 255],   // искры следа
    4: [122, 190, 92],    // трава
    5: [122, 88, 62],     // древесина
    6: [86, 168, 96],     // листва
    7: [66, 44, 60],      // плоть монстра
    8: [255, 96, 52]      // угли монстра
  };

  G.Mat = { ROLE, presets: M, COLORS };
})(typeof self !== 'undefined' ? self : globalThis);
