// math2d.js — плоская математика песочницы (зеркало src/phys/math2d.hpp).
// Вектор, ГПСЧ Xorshift64 на BigInt, хеш, шум и завихрения — как в C++.
(function (root) {
  'use strict';
  const G = (root.Glade = root.Glade || {});
  const TAU = 6.283185307179586;

  const v2 = (x, y) => ({ x: x, y: y });
  const add = (a, b) => ({ x: a.x + b.x, y: a.y + b.y });
  const sub = (a, b) => ({ x: a.x - b.x, y: a.y - b.y });
  const mul = (a, s) => ({ x: a.x * s, y: a.y * s });
  const dot = (a, b) => a.x * b.x + a.y * b.y;
  const len = (a) => Math.sqrt(a.x * a.x + a.y * a.y);
  const norm = (a) => {
    const l = len(a);
    return l > 1e-9 ? { x: a.x / l, y: a.y / l } : { x: 0, y: 0 };
  };
  const lerp = (a, b, t) => ({ x: a.x + (b.x - a.x) * t,
                               y: a.y + (b.y - a.y) * t });
  const clampd = (v, lo, hi) => (v < lo ? lo : (v > hi ? hi : v));
  const lerpd = (a, b, t) => a + (b - a) * t;
  const rotate = (v, ang) => {
    const c = Math.cos(ang);
    const s = Math.sin(ang);
    return { x: v.x * c - v.y * s, y: v.x * s + v.y * c };
  };
  const clampBox = (p, x0, y0, x1, y1) =>
    ({ x: clampd(p.x, x0, x1), y: clampd(p.y, y0, y1) });
  const fromAngle = (a) => ({ x: Math.cos(a), y: Math.sin(a) });

  const MASK64 = (1n << 64n) - 1n;
  class Rng {
    constructor(seed) {
      const s = BigInt(seed >>> 0);
      this.state = s === 0n ? 1n : s;
    }
    next() {
      let x = this.state;
      x ^= (x << 13n) & MASK64;
      x ^= x >> 7n;
      x ^= (x << 17n) & MASK64;
      this.state = x;
      return x;
    }
    f01() {
      return Number(this.next() >> 11n) * (1.0 / 9007199254740992.0);
    }
    range(a, b) { return a + (b - a) * this.f01(); }
  }

  function hashU(x) {
    x = x >>> 0;
    x ^= x >>> 16;
    x = Math.imul(x, 0x7feb352d) >>> 0;
    x ^= x >>> 15;
    x = Math.imul(x, 0x846ca68b) >>> 0;
    x ^= x >>> 16;
    return x >>> 0;
  }
  const hash01 = (x) => (hashU(x) & 0xFFFFFF) / 16777216.0;
  const hash01xy = (xi, yi, seed) =>
    hash01((Math.imul(xi | 0, 374761393) ^ Math.imul(yi | 0, 668265263) ^
            (seed >>> 0)) >>> 0);

  function vnoise(x, y, seed) {
    const xi = Math.floor(x), yi = Math.floor(y);
    const fx = x - xi, fy = y - yi;
    const ux = fx * fx * (3.0 - 2.0 * fx);
    const uy = fy * fy * (3.0 - 2.0 * fy);
    const a = hash01xy(xi, yi, seed);
    const b = hash01xy(xi + 1, yi, seed);
    const c = hash01xy(xi, yi + 1, seed);
    const d = hash01xy(xi + 1, yi + 1, seed);
    return lerpd(lerpd(a, b, ux), lerpd(c, d, ux), uy);
  }

  function fbm2(x, y, seed) {
    let v = vnoise(x, y, seed) * 0.62;
    v += vnoise(x * 2.03, y * 2.03, (seed + 17) >>> 0) * 0.26;
    v += vnoise(x * 4.11, y * 4.11, (seed + 53) >>> 0) * 0.12;
    return v * 2.0 - 1.0;
  }

  function curl2(x, y, seed) {
    const e = 0.35;
    const n1 = fbm2(x, y + e, seed);
    const n2 = fbm2(x, y - e, seed);
    const n3 = fbm2(x + e, y, (seed + 101) >>> 0);
    const n4 = fbm2(x - e, y, (seed + 101) >>> 0);
    return { x: (n1 - n2) / (2.0 * e), y: -(n3 - n4) / (2.0 * e) };
  }

  G.M = { TAU, v2, add, sub, mul, dot, len, norm, lerp, clampd, lerpd,
          rotate, clampBox, fromAngle, Rng, hashU, hash01, hash01xy,
          vnoise, fbm2, curl2 };
})(typeof self !== 'undefined' ? self : globalThis);
