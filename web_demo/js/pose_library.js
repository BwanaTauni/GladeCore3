// pose_library.js — библиотека ключевых поз и кривых движения (зеркало
// src/phys/pose_library.cpp бит-в-бит): замах с перехлёстом, взрывной удар,
// критическая пружина, три фазы стойки, четыре фазы бега, комбо из трёх
// ударов, рывок и баллистическое отбрасывание.
(function (root) {
  'use strict';
  const G = (root.Glade = root.Glade || {});
  const M = () => G.M;
  const kPi = 3.141592653589793;
  const kRunKeys = 4;

  function K(px, py, lean, tilt, sl, sr, el, er, hl, hr, kl, kr, arc) {
    return { pelvisOffset: { x: px, y: py }, torsoLean: lean, headTilt: tilt,
      shoulderL: sl, shoulderR: sr, elbowL: el, elbowR: er,
      hipL: hl, hipR: hr, kneeL: kl, kneeR: kr, weaponArc: arc || 0 };
  }
  function sinPart(t, zeta) {
    if (zeta >= 1.0) {
      const w = Math.sqrt(Math.max(1e-6, zeta * zeta - 1.0));
      return 0.5 * (Math.exp(-(zeta - w) * t) + Math.exp(-(zeta + w) * t)) +
        (zeta / (2.0 * w)) * (Math.exp(-(zeta - w) * t) -
          Math.exp(-(zeta + w) * t));
    }
    const w = Math.sqrt(Math.max(1e-6, 1 - zeta * zeta));
    return Math.exp(-zeta * t) * (Math.cos(w * t) +
      (zeta / w) * Math.sin(w * t));
  }
  function easeInBack(t) {
    t = M().clampd(t, 0, 1);
    const c1 = 1.70158, c3 = c1 + 1;
    return c3 * t * t * t - c1 * t * t;
  }
  function easeOutExpo(t) {
    t = M().clampd(t, 0, 1);
    if (t >= 1) return 1;
    return 1 - Math.pow(2, -10 * t);
  }
  function easeOutQuint(t) {
    t = M().clampd(t, 0, 1);
    const u = 1 - t;
    return 1 - u * u * u * u * u;
  }
  function critSpring(t, zeta) {
    if (t <= 0) return 0;
    zeta = M().clampd(zeta, 0.05, 1.3);
    return 1 - sinPart(t, zeta);
  }
  function spring01(f, zeta) {
    f = M().clampd(f, 0, 1);
    const span = 3.0;
    const norm = critSpring(span, zeta);
    return M().clampd(critSpring(f * span, zeta) / norm, 0, 1);
  }
  function lerpKey(a, b, t) {
    const L = M().lerpd;
    return { pelvisOffset: { x: a.pelvisOffset.x +
      (b.pelvisOffset.x - a.pelvisOffset.x) * t,
      y: a.pelvisOffset.y + (b.pelvisOffset.y - a.pelvisOffset.y) * t },
      torsoLean: L(a.torsoLean, b.torsoLean, t),
      headTilt: L(a.headTilt, b.headTilt, t),
      shoulderL: L(a.shoulderL, b.shoulderL, t),
      shoulderR: L(a.shoulderR, b.shoulderR, t),
      elbowL: L(a.elbowL, b.elbowL, t), elbowR: L(a.elbowR, b.elbowR, t),
      hipL: L(a.hipL, b.hipL, t), hipR: L(a.hipR, b.hipR, t),
      kneeL: L(a.kneeL, b.kneeL, t), kneeR: L(a.kneeR, b.kneeR, t),
      weaponArc: L(a.weaponArc, b.weaponArc, t) };
  }

  // Таблицы ключевых поз — зеркало pose_library_tables.hpp (строка: px, py,
  // наклон, голова, плечи L/R, локти L/R, бёдра L/R, колени L/R, дуга).
  const kIdleRows = [
    [0.0, 1.5, 0.14, -0.05, 1.95, 1.15, 0.55, 0.85, -0.14, 0.38, 0.34, 0.36, 0.0],
    [2.4, 3.0, 0.20, -0.07, 2.06, 1.05, 0.46, 0.74, -0.10, 0.40, 0.36, 0.33, 0.0],
    [0.8, 2.0, 0.16, -0.05, 2.00, 1.22, 0.60, 0.96, -0.15, 0.36, 0.34, 0.36, 0.0]
  ];
  const kRunRows = [
    [0.0, 5.0, 0.28, -0.10, 2.45, 0.85, 0.85, 1.10, -0.25, 0.55, 0.30, 0.30, 0.0],
    [0.0, 0.0, 0.30, -0.08, 1.75, 1.60, 1.05, 1.05, -0.05, 0.30, 0.45, 0.95, 0.0],
    [0.0, -3.0, 0.34, -0.12, 0.90, 2.40, 1.10, 0.85, -0.50, 0.62, 0.20, 0.30, 0.0],
    [0.0, -10.0, 0.38, -0.14, 1.30, 2.10, 1.00, 0.95, -0.20, 0.70, 0.70, 0.55, 0.0]
  ];
  // Замах -1.95..-1.35, активный удар строго по передней (+X) дуге:
  // -1.35 -> 0.0 -> +0.55, кисть всегда перед грудью (зеркало C++).
  const kSlashRows = [
    [-2.0, 4.0, 0.22, -0.05, 1.75, -1.95, 0.65, 0.80, -0.16, 0.38, 0.34, 0.36, 0.0],
    [-4.0, 8.0, 0.32, -0.04, 1.70, -1.35, 0.75, 0.60, -0.20, 0.34, 0.42, 0.48, 0.0],
    [7.0, 4.0, 0.30, -0.06, 2.20, 0.00, 0.50, 0.15, -0.24, 0.62, 0.28, 0.36, 1.0],
    [3.0, 6.0, 0.24, -0.05, 1.90, 0.55, 0.60, 0.40, -0.18, 0.46, 0.36, 0.42, 1.0]
  ];
  const kUpperRows = [
    [0.0, 3.0, 0.21, -0.05, 1.85, 1.20, 0.70, 0.95, -0.15, 0.36, 0.34, 0.36, 0.0],
    [-2.0, 12.0, 0.34, -0.04, 1.85, 1.55, 0.80, 1.25, -0.22, 0.40, 0.38, 0.58, 0.0],
    [4.0, 0.0, 0.26, -0.10, 2.30, -1.15, 0.45, 0.10, -0.14, 0.40, 0.30, 0.26, 1.0],
    [2.0, 3.0, 0.22, -0.06, 2.10, -1.35, 0.55, 0.30, -0.16, 0.38, 0.32, 0.34, 1.0]
  ];
  const kSlamRows = [
    [0.0, 10.0, 0.28, -0.06, 1.60, 1.30, 0.65, 0.60, -0.18, 0.36, 0.40, 0.52, 0.0],
    [-2.0, -30.0, 0.24, -0.10, -1.35, -1.20, 0.55, 0.50, -0.16, 0.36, 0.66, 0.58, 0.0],
    [8.0, 14.0, 0.38, -0.02, 1.70, 1.30, 0.30, 0.12, -0.22, 0.48, 0.42, 0.52, 1.0],
    [4.0, 18.0, 0.32, -0.02, 1.50, 1.42, 0.45, 0.30, -0.18, 0.42, 0.48, 0.54, 1.0]
  ];
  function rowToKey(r) {
    return K(r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8], r[9],
      r[10], r[11], r[12]);
  }
  function idleKeys(i) { return rowToKey(kIdleRows[i % 3]); }
  function runKeys(i) { return rowToKey(kRunRows[i % 4]); }

  // Шкала сегмента: 0..0.22 тугая пружина-замах, 0.22..0.38 взрыв
  // easeOutExpo, 0.38..1.0 фиксация низкой стойки (зеркало C++ scalePos).
  function scalePos(u) {
    const a = 0.22, b = 0.38;
    if (u < a) return easeInBack(u / a) * 0.5 + (u / a) * 0.5;
    if (u < b) return 1.0 + easeOutExpo((u - a) / (b - a));
    return 2.0 + easeOutQuint((u - b) / (1.0 - b));
  }
  // Сегмент комбо: 4 ключа, три доли шкалы; arc — доля пройденной дуги.
  function comboEval(step, u, out) {
    const src = step === 0 ? kSlashRows : step === 1 ? kUpperRows : kSlamRows;
    const keys = [rowToKey(src[0]), rowToKey(src[1]), rowToKey(src[2]),
      rowToKey(src[3])];
    let e = scalePos(u);
    let seg = 0;
    while (seg < 3 && e >= 1.0) { e -= 1.0; ++seg; }
    if (seg >= 3) { seg = 2; e = 1.0; }
    e = M().clampd(e, 0, 1);
    const k = lerpKey(keys[seg], keys[seg + 1], e);
    const arc = M().clampd((u - 0.22) / (0.38 - 0.22), 0, 1);
    k.weaponArc = arc;
    if (out) out.arc = arc;
    return k;
  }

  function evalIdlePose(t) {
    const period = 3.6;
    const ph = t * (2.0 * kPi / period);
    const seg = ph / (2.0 * kPi / 3.0);
    const i = ((Math.floor(seg) % 3) + 3) % 3;
    const f = seg - Math.floor(seg);
    return lerpKey(idleKeys(i), idleKeys((i + 1) % 3), spring01(f, 1.05));
  }
  function evalRunPose(cycle) {
    let seg = cycle / (2.0 * kPi) * kRunKeys;
    seg = seg - Math.floor(seg / kRunKeys) * kRunKeys;
    const i = ((Math.floor(seg) % kRunKeys) + kRunKeys) % kRunKeys;
    const f = seg - Math.floor(seg);
    let e = f < 0.5 ? easeOutQuint(f * 2.0) * 0.5
      : 0.5 + (1.0 - easeOutQuint((1.0 - f) * 2.0)) * 0.5;
    e = M().clampd(e, 0, 1);
    return lerpKey(runKeys(i), runKeys((i + 1) % kRunKeys), e);
  }
  function evalComboPose(comboStep, u) {
    const out = { arc: 0 };
    const k = comboEval(M().clampd(comboStep | 0, 0, 2), M().clampd(u, 0, 1), out);
    return k;
  }
  // Рывок: низкий брейс вперёд, задняя нога толкает, наклон 0.28..0.38.
  function evalDashPose(u) {
    const rows = [
      K(0.0, 6.0, 0.30, -0.08, 2.15, 1.05, 0.70, 0.80, -0.22, 0.44, 0.38, 0.44),
      K(8.0, 5.0, 0.38, -0.14, 2.45, -2.10, 0.35, 0.35, -0.34, 0.62, 0.28, 0.38),
      K(2.0, 4.0, 0.28, -0.08, 2.05, 1.35, 0.65, 0.80, -0.20, 0.44, 0.36, 0.42)
    ];
    if (u < 0.22) return lerpKey(rows[0], rows[1], easeOutExpo(u / 0.22));
    if (u < 0.72) return rows[1];
    return lerpKey(rows[1], rows[2], easeOutQuint((u - 0.72) / 0.28));
  }
  // Отбрасывание: в полёте прогиб назад, скольжение низко вперёд, вставание.
  function evalKnockbackPose(u, grounded) {
    const rows = [
      K(-4.0, -12.0, -0.30, -0.20, 2.60, -0.45, 0.40, 0.30, 0.55, -0.35, 0.70, 0.55),
      K(-2.0, 26.0, 0.34, -0.06, 2.35, 1.05, 0.55, 0.45, -0.24, 0.32, 0.62, 0.55),
      K(0.0, 12.0, 0.30, -0.04, 1.95, 1.30, 0.70, 0.95, -0.12, 0.40, 0.38, 0.46)
    ];
    const air = rows[0], slide = rows[1], rise = rows[2], stance = idleKeys(0);
    voidR(grounded);
    if (u < 0.42) return air;
    if (u < 0.58) return lerpKey(air, slide, easeOutExpo((u - 0.42) / 0.16));
    if (u < 0.80) return lerpKey(slide, rise, easeOutQuint((u - 0.58) / 0.22));
    return lerpKey(rise, stance, spring01((u - 0.80) / 0.20, 1.05));
  }
  function voidR(x) { return x; }
  function blendKeyPose(a, b, t) { return lerpKey(a, b, M().clampd(t, 0, 1)); }

  // Ключевая поза -> локальные суставы Pose. Таз ставится от опорной ступни:
  // нижняя нога прижата к земле (y = 0), высота таза идёт от сгиба колена,
  // корпус и голова едут вместе с тазом, не заваливаясь назад.
  function keyToPose(k) {
    const P = G.Pose;
    const th = P.kThigh, sh = P.kThigh * 0.95;
    function legRel(hipA, kneeA) {
      const kx = Math.sin(hipA) * th, ky = Math.cos(hipA) * th;
      const ka = hipA - kneeA;
      return { x: kx + Math.sin(ka) * sh, y: ky + Math.cos(ka) * sh + P.kAnkleH };
    }
    const relL = legRel(k.hipL, k.kneeL);
    const relR = legRel(k.hipR, k.kneeR);
    const support = Math.max(relL.y, relR.y);
    const mid = 0.5 * (relL.x + relR.x);
    const hip = { x: mid + k.pelvisOffset.x * 0.25,
      y: -support + k.pelvisOffset.y * 0.35 };
    const footL = { x: relL.x + hip.x - mid, y: Math.min(0, relL.y + hip.y) };
    const footR = { x: relR.x + hip.x - mid, y: Math.min(0, relR.y + hip.y) };
    const lean = k.torsoLean;
    const sx = Math.sin(lean), sy = Math.cos(lean);
    const chest = { x: hip.x + P.kSpine * sx, y: hip.y - P.kSpine * sy };
    const neck = { x: chest.x + P.kNeck * sx * 0.8, y: chest.y - P.kNeck * sy };
    const head = { x: neck.x + P.kHeadUp * (sx + Math.sin(k.headTilt)),
      y: neck.y - P.kHeadUp * sy };
    const handR = { x: Math.cos(k.shoulderR) * 54.0, y: Math.sin(k.shoulderR) * 54.0 };
    const handL = { x: Math.cos(k.shoulderL) * 54.0, y: Math.sin(k.shoulderL) * 54.0 };
    return { hip, chest, neck, head, handL, handR, footL, footR };
  }

  G.PoseLib = { KeyPose: K, easeInBack, easeOutExpo, easeOutQuint, critSpring,
    spring01, evalIdlePose, evalRunPose, evalComboPose, evalDashPose,
    evalKnockbackPose, blendKeyPose, keyToPose };
})(typeof self !== 'undefined' ? self : globalThis);
