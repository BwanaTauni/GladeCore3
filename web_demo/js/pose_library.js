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
    zeta = M().clampd(zeta, 0.05, 0.99);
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

  // Ключи стойки: охрана справа, вес на левой, дыхание груди.
  function idleKeys(i) {
    if (i === 0) return K(-1.5, -1.0, -0.035, 0.02, 1.95, 1.15, 0.55, 0.85,
      -0.10, 0.14, 0.16, 0.20);
    if (i === 1) return K(1.8, 1.2, 0.045, -0.03, 2.10, 1.02, 0.42, 0.72,
      0.06, 0.18, 0.10, 0.26);
    return K(0.4, 0.8, 0.015, 0.0, 2.02, 1.22, 0.62, 0.98,
      -0.04, 0.10, 0.14, 0.18);
  }
  // Ключи бега: 0 Contact, 1 Passing, 2 PushOff, 3 Flight.
  function runKeys(i) {
    if (i === 0) return K(0.0, 6.0, 0.34, -0.12, 2.45, 0.85, 0.85, 1.10,
      0.62, -0.58, 0.22, 0.75);
    if (i === 1) return K(0.0, -1.0, 0.30, -0.08, 1.75, 1.60, 1.05, 1.05,
      0.10, 0.38, 0.16, 1.15);
    if (i === 2) return K(0.0, -4.0, 0.36, -0.14, 0.90, 2.40, 1.10, 0.85,
      -0.50, 0.60, 0.70, 0.24);
    return K(0.0, -8.0, 0.40, -0.16, 1.30, 2.10, 1.00, 0.95,
      -0.28, 0.72, 0.95, 0.62);
  }
  // Ключи косого удара (шаг 0), апперкота (шаг 1), слэма (шаг 2).
  function slashKeys(i) {
    if (i === 0) return K(-4.0, 3.0, -0.16, 0.06, 1.60, -2.55, 0.70, 0.55,
      -0.18, 0.10, 0.26, 0.20);
    if (i === 1) return K(7.0, 2.0, 0.24, -0.08, 2.20, 0.55, 0.50, 0.15,
      -0.24, 0.30, 0.28, 0.34, 1.0);
    return K(3.0, 1.0, 0.10, 0.0, 1.90, 1.85, 0.60, 0.35,
      -0.12, 0.18, 0.20, 0.22, 1.0);
  }
  function upperKeys(i) {
    if (i === 0) return K(-3.0, 14.0, 0.18, 0.04, 1.85, 1.55, 0.80, 1.25,
      0.26, 0.22, 0.85, 0.80);
    if (i === 1) return K(4.0, -6.0, -0.20, -0.14, 2.30, -1.15, 0.45, 0.10,
      -0.10, 0.14, 0.08, 0.10, 1.0);
    return K(2.0, -2.0, -0.08, -0.06, 2.10, -1.60, 0.55, 0.30,
      -0.04, 0.08, 0.12, 0.14, 1.0);
  }
  function slamKeys(i) {
    if (i === 0) return K(-2.0, -18.0, -0.24, -0.16, -1.35, -1.20, 0.55, 0.50,
      0.34, 0.10, 1.00, 0.70);
    if (i === 1) return K(-4.0, -22.0, -0.34, -0.10, -1.85, -1.75, 0.35, 0.30,
      0.20, -0.06, 0.75, 0.45);
    if (i === 2) return K(8.0, 16.0, 0.46, 0.10, 1.70, 1.30, 0.30, 0.12,
      -0.30, 0.42, 0.70, 0.80, 1.0);
    return K(4.0, 22.0, 0.38, 0.06, 1.50, 1.42, 0.45, 0.30,
      0.30, 0.36, 1.00, 1.05, 1.0);
  }

  // Сегмент комбо: 4 ключа и три доли шкалы (замах, удар, проводка).
  function comboEval(step, u, out) {
    const keys = step === 0 ? [slashKeys(0), slashKeys(1), slashKeys(2),
      slashKeys(3)] : step === 1 ? [upperKeys(0), upperKeys(1), upperKeys(2),
      upperKeys(3)] : [slamKeys(0), slamKeys(1), slamKeys(2), slamKeys(3)];
    const cuts = step === 0 ? [0.25, 0.55, 1.0]
      : step === 1 ? [0.30, 0.52, 1.0] : [0.30, 0.45, 0.70];
    let e;
    if (step === 0) {
      if (u < cuts[0]) e = easeInBack(u / cuts[0]) * 0.55 + (u / cuts[0]) * 0.45;
      else if (u < cuts[1]) e = 1.0 + easeOutExpo((u - cuts[0]) / (cuts[1] - cuts[0]));
      else e = 2.0 + (u - cuts[1]) / (cuts[2] - cuts[1]);
    } else if (step === 1) {
      if (u < cuts[0]) e = easeInBack(u / cuts[0]) * 0.5 + (u / cuts[0]) * 0.5;
      else if (u < cuts[1]) e = 1.0 + easeOutExpo((u - cuts[0]) / (cuts[1] - cuts[0]));
      else e = 2.0 + (u - cuts[1]) / (cuts[2] - cuts[1]);
    } else {
      if (u < cuts[0]) e = (u / cuts[0]) * 2.0;
      else if (u < cuts[2]) e = 2.0 + easeOutExpo((u - cuts[0]) / (cuts[2] - cuts[0]));
      else e = 3.0;
    }
    let seg = 0;
    while (seg < 3 && e >= 1.0) { e -= 1.0; ++seg; }
    if (seg >= 3) { seg = 2; e = 1.0; }
    e = M().clampd(e, 0, 1);
    const k = lerpKey(keys[seg], keys[seg + 1], e);
    const arc = step === 2 ? M().clampd((u - cuts[0]) / (cuts[2] - cuts[0]), 0, 1)
      : M().clampd((u - cuts[0]) / (cuts[1] - cuts[0]), 0, 1);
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
    return lerpKey(idleKeys(i), idleKeys((i + 1) % 3), spring01(f, 0.86));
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
  function evalDashPose(u) {
    const a = K(-3.0, 8.0, 0.30, -0.10, 2.20, -2.30, 0.80, 0.40, 0.42, -0.35, 0.55, 0.60);
    const b = K(8.0, 10.0, 0.78, -0.30, 2.75, 2.60, 0.30, 0.25, 0.80, -0.72, 0.35, 0.55);
    const c = K(2.0, 6.0, 0.42, -0.12, 2.15, 1.80, 0.65, 0.70, 0.20, -0.10, 0.50, 0.45);
    if (u < 0.22) return lerpKey(a, b, easeOutExpo(u / 0.22));
    if (u < 0.72) return b;
    return lerpKey(b, c, easeOutQuint((u - 0.72) / 0.28));
  }
  function evalKnockbackPose(u, grounded) {
    const air = K(-4.0, -12.0, -0.30, -0.20, 2.60, -0.45, 0.40, 0.30, 0.55, -0.35, 0.70, 0.55);
    const slide = K(-2.0, 26.0, -0.46, -0.10, 2.35, -0.15, 0.55, 0.45, 0.95, 0.55, 0.45, 0.60);
    const rise = K(0.0, 18.0, 0.30, 0.04, 1.95, 1.30, 0.70, 0.95, 0.40, 0.10, 0.95, 0.70);
    const stance = idleKeys(0);
    if (u < 0.42) return air;
    if (u < 0.58) return lerpKey(air, slide, easeOutExpo((u - 0.42) / 0.16));
    if (u < 0.80) return lerpKey(slide, rise, easeOutQuint((u - 0.58) / 0.22));
    return lerpKey(rise, stance, spring01((u - 0.80) / 0.20, 0.92));
  }
  function blendKeyPose(a, b, t) { return lerpKey(a, b, M().clampd(t, 0, 1)); }

  // Ключевая поза -> локальные суставы Pose: таз, корпус, голова, кисти, ступни.
  function keyToPose(k) {
    const P = G.Pose;
    const hipH = P.kHipH - 4.0;
    const hip = { x: k.pelvisOffset.x, y: -hipH + k.pelvisOffset.y };
    const lean = k.torsoLean;
    const sx = Math.sin(lean), sy = Math.cos(lean);
    const chest = { x: hip.x + P.kSpine * sx, y: hip.y - P.kSpine * sy };
    const neck = { x: chest.x + P.kNeck * sx * 0.8, y: chest.y - P.kNeck * sy };
    const head = { x: neck.x + P.kHeadUp * (sx + Math.sin(k.headTilt)),
      y: neck.y - P.kHeadUp * sy };
    const reach = 54.0, reachL = 54.0;
    const handR = { x: Math.cos(k.shoulderR) * reach, y: Math.sin(k.shoulderR) * reach };
    const handL = { x: Math.cos(k.shoulderL) * reachL, y: Math.sin(k.shoulderL) * reachL };
    const th = P.kThigh, sh = P.kThigh * 0.95;
    function leg(hipA, kneeA) {
      const kx = Math.sin(hipA) * th;
      const ky = Math.cos(hipA) * th;
      const ka = hipA - kneeA;
      const ax = kx + Math.sin(ka) * sh;
      const ay = ky + Math.cos(ka) * sh;
      const footY = -hipH + k.pelvisOffset.y + ay;
      return { x: ax, y: Math.min(0, footY + P.kAnkleH) };
    }
    return { hip, chest, neck, head, handL, handR,
      footL: leg(k.hipL, k.kneeL), footR: leg(k.hipR, k.kneeR) };
  }

  G.PoseLib = { KeyPose: K, easeInBack, easeOutExpo, easeOutQuint, critSpring,
    spring01, evalIdlePose, evalRunPose, evalComboPose, evalDashPose,
    evalKnockbackPose, blendKeyPose, keyToPose };
})(typeof self !== 'undefined' ? self : globalThis);
