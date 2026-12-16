// grass_field.js — поле травы (зеркало src/phys/grass_field.cpp): 180 лезвий,
// пружина наклона, ветер и порыв, примятость ступнёй, толчок ударной волны.
(function (root) {
  'use strict';
  const G = (root.Glade = root.Glade || {});
  const M = () => G.M;

  const kWindLean = 0.0035;
  const kLeanSpring = 0.085;
  const kLeanDamp = 0.85;
  const kCrushDecay = 1.5;
  const kCrushLean = 1.22;
  const kMaxLean = 1.45;
  const BLADES = 180;
  const SEGS = 3;

  class GrassField {
    constructor() {
      this.count = 0;
      this.blades = [];
      this.mat = G.Mat.presets.grassBlade;
    }

    build(rng, x0, x1, y, scale) {
      this.count = 0;
      this.blades.length = 0;
      for (let i = 0; i < BLADES; ++i) {
        const t = (i + 0.5) / BLADES;
        const jitter = rng.range(-1, 1) * ((x1 - x0) / BLADES) * 1.6;
        const height = rng.range(24.0, 46.0) * scale;
        const phase = rng.f01() * M().TAU;
        const lean = rng.range(-0.08, 0.08);
        const crushDir = rng.f01() < 0.5 ? -1 : 1;
        this.blades.push({
          x: x0 + (x1 - x0) * t + jitter,
          y: y,
          height: height,
          lean: lean,
          leanVel: 0,
          phase: phase,
          crush: 0,
          crushDir: crushDir
        });
        ++this.count;
      }
    }

    crushAt(x, radius, dirX, strength) {
      for (let i = 0; i < this.count; ++i) {
        const b = this.blades[i];
        const d = Math.abs(b.x - x);
        if (d > radius) continue;
        const k = (1.0 - d / radius) * strength;
        if (k > b.crush) {
          b.crush = k;
          b.crushDir = dirX >= 0 ? 1 : -1;
        }
      }
    }

    blast(center, radius, dir, force) {
      const m = M();
      const d = m.norm(dir);
      for (let i = 0; i < this.count; ++i) {
        const b = this.blades[i];
        const ox = b.x - center.x, oy = b.y - center.y;
        const dist = Math.sqrt(ox * ox + oy * oy);
        if (dist > radius) continue;
        const fall = 1.0 - dist / radius;
        const away = m.norm({ x: ox, y: oy });
        const push = (d.x * 0.6 + away.x * 0.7) * force * fall * 0.004;
        b.leanVel += push;
        if (b.crush < 0.35 * fall) b.crush = 0.35 * fall;
      }
    }

    step(dt, wind, time) {
      const m = M();
      const k = this.mat.stiffness * kLeanSpring;
      const d = this.mat.damping * kLeanDamp;
      const windLean = wind.vec.x * this.mat.windSensitivity * kWindLean;
      for (let i = 0; i < this.count; ++i) {
        const b = this.blades[i];
        const sway = Math.sin(time * 2.7 + b.phase) * 0.07;
        let target = windLean + sway;
        if (b.crush > 0) {
          target = m.lerpd(target, b.crushDir * kCrushLean, b.crush);
          b.crush -= dt * kCrushDecay;
          if (b.crush < 0) b.crush = 0;
        }
        target = m.clampd(target, -kMaxLean, kMaxLean);
        const acc = (target - b.lean) * k - b.leanVel * d;
        b.leanVel += acc * dt;
        b.lean += b.leanVel * dt;
        b.lean = m.clampd(b.lean, -kMaxLean - 0.1, kMaxLean + 0.1);
      }
    }

    pointOf(i, seg) {
      const b = this.blades[i];
      const shrink = 1.0 - 0.42 * b.crush;
      const full = b.height * shrink;
      const segLen = full / SEGS;
      let px = b.x, py = b.y;
      for (let s = 0; s < seg; ++s) {
        const frac = (s + 1) / SEGS;
        const ang = b.lean * frac;
        px += Math.sin(ang) * segLen;
        py += -Math.cos(ang) * segLen;
      }
      return { x: px, y: py };
    }

    tipOf(i) { return this.pointOf(i, SEGS); }
  }

  G.GrassField = GrassField;
})(typeof self !== 'undefined' ? self : globalThis);
