// atom_world.js — мир атомов песочницы (зеркало src/phys/atom_world.cpp):
// пружины Гука к костям, вихри, ветер, тяга, упругая земля, круговорот
// мигающих атомов и ударная волна с разлётом и сборкой.
(function (root) {
  'use strict';
  const G = (root.Glade = root.Glade || {});
  const M = () => G.M;

  const kCurlSeed = 0x51ED270B;
  const kCurlScale = 0.018;
  const kCurlAmp = 55.0;
  const kMaxSpeed = 1600.0;
  const kBounce = 0.34;
  const kGroundFriction = 0.70;
  const kHeatCool = 0.85;
  const kStunSpring = 0.06;
  const kStunDamp = 0.35;
  const kStunGravity = 320.0;
  const kStunTime = 0.85;
  const kBlastScale = 6.0;

  function heatOfRole(role) {
    if (role === 1 || role === 8) return 0.95;
    if (role === 3) return 0.85;
    return 0.0;
  }

  class AtomWorld {
    constructor(seed) {
      this.capacity = 4096;
      this.groundY = 0.0;
      this.atoms = [];
      this.rng = new (M().Rng)(seed === undefined ? 12345 : seed);
    }

    reset(seed) {
      this.rng = new (M().Rng)(seed);
      this.atoms.length = 0;
    }

    // Создать атом: активный, с размером/прозрачностью из пресета.
    spawn(boneId, anchorOffset, mat) {
      const rng = this.rng;
      let idx = -1;
      for (let i = 0; i < this.atoms.length; ++i)
        if (!this.atoms[i].active) { idx = i; break; }
      if (idx < 0) idx = this.atoms.length;
      const a = {
        pos: { x: 0, y: 0 }, vel: { x: 0, y: 0 }, anchorOffset: anchorOffset,
        boneId: boneId, mat: mat, age: 0, maxLife: 0, size: 2, alpha: 1,
        heat: 0, phase: 0, stun: 0, active: true, oneShot: false,
        baseSize: 2, baseAlpha: 1
      };
      a.phase = rng.f01() * M().TAU;
      a.baseSize = rng.range(mat.minSize, mat.maxSize);
      a.baseAlpha = rng.range(mat.minAlpha, mat.maxAlpha);
      a.size = a.baseSize;
      a.alpha = a.baseAlpha;
      if (mat.maxLife > 0) {
        a.maxLife = rng.range(mat.minLife, mat.maxLife);
        a.age = rng.range(0, a.maxLife);
      }
      a.heat = heatOfRole(mat.roleTag);
      this.atoms[idx] = a;
      return a;
    }

    anchorOf(a, bones, boneCount) {
      if (!bones || boneCount <= 0) return a.anchorOffset;
      let id = a.boneId;
      if (id < 0) id = 0;
      if (id >= boneCount) id = boneCount - 1;
      const b = bones[id];
      return M().add(b.pos, M().rotate(a.anchorOffset, b.angle));
    }

    snapToBones(bones, boneCount) {
      for (const a of this.atoms) {
        if (!a.active) continue;
        a.pos = this.anchorOf(a, bones, boneCount);
        a.vel = { x: 0, y: 0 };
      }
    }

    countActive() {
      let n = 0;
      for (const a of this.atoms) if (a.active) ++n;
      return n;
    }

    respawn(a, bones, boneCount) {
      const rng = this.rng;
      const base = this.anchorOf(a, bones, boneCount);
      const spread = 4.0 + 0.35 * M().len(a.anchorOffset);
      a.age = 0;
      a.maxLife = rng.range(a.mat.minLife, a.mat.maxLife);
      a.baseSize = rng.range(a.mat.minSize, a.mat.maxSize);
      a.baseAlpha = rng.range(a.mat.minAlpha, a.mat.maxAlpha);
      a.size = a.baseSize;
      a.alpha = 0;
      a.heat = heatOfRole(a.mat.roleTag);
      if (a.mat.stiffness <= 0) {
        a.pos = { x: base.x + rng.range(-46, 46),
                  y: base.y + rng.range(-150, -70) };
        a.vel = { x: rng.range(-10, 10), y: rng.range(0, 12) };
        return;
      }
      a.pos = { x: base.x + rng.range(-spread, spread),
                y: base.y + rng.range(-spread * 0.5, spread * 0.5) };
      a.vel = { x: rng.range(-14, 14), y: rng.range(-22, 4) };
    }

    updateFade(a) {
      if (a.maxLife <= 0) { a.alpha = a.baseAlpha; a.size = a.baseSize; return; }
      const t = M().clampd(a.age / a.maxLife, 0, 1);
      let fade = 1.0;
      if (t < 0.18) fade = t / 0.18;
      else if (t > 0.62) fade = (1.0 - t) / 0.38;
      a.alpha = a.baseAlpha * M().clampd(fade, 0, 1);
      a.size = a.baseSize * (0.75 + 0.5 * t);
    }

    stepAtom(a, bones, boneCount, wind, time, dt) {
      const m = M();
      const anchor = this.anchorOf(a, bones, boneCount);
      let ks = 1.0, kd = 1.0;
      if (a.stun > 0) {
        a.stun -= dt;
        ks = kStunSpring;
        kd = kStunDamp;
      }
      const k = a.mat.stiffness * ks / a.mat.mass;
      const d = a.mat.damping * kd / a.mat.mass;
      const acc = {
        x: (anchor.x - a.pos.x) * k - a.vel.x * d,
        y: (anchor.y - a.pos.y) * k - a.vel.y * d + (a.stun > 0 ? kStunGravity : 0)
      };
      const sway = 1.0 + 0.35 * Math.sin(time * 2.3 + a.phase * 3.0);
      acc.x += wind.vec.x * a.mat.windSensitivity * sway;
      acc.y += wind.vec.y * a.mat.windSensitivity * sway;
      if (a.mat.turbulence > 0) {
        const c = m.curl2(a.pos.x * kCurlScale + a.phase * 0.37,
                          a.pos.y * kCurlScale + time * 0.11, kCurlSeed);
        acc.x += c.x * a.mat.turbulence * kCurlAmp;
        acc.y += c.y * a.mat.turbulence * kCurlAmp;
      }
      acc.y -= a.mat.buoyancy;
      a.vel.x += acc.x * dt;
      a.vel.y += acc.y * dt;
      const speed = m.len(a.vel);
      if (speed > kMaxSpeed) {
        const f = kMaxSpeed / speed;
        a.vel.x *= f; a.vel.y *= f;
      }
      a.pos.x += a.vel.x * dt;
      a.pos.y += a.vel.y * dt;
      if (a.pos.y > this.groundY) {
        a.pos.y = this.groundY;
        if (a.vel.y > 0) a.vel.y = -a.vel.y * kBounce;
        a.vel.x *= kGroundFriction;
      }
      a.heat -= dt * kHeatCool;
      if (a.heat < 0) a.heat = 0;
      this.updateFade(a);
    }

    step(dt, bones, boneCount, wind, time) {
      dt = M().clampd(dt, 0.0001, 0.05);
      for (const a of this.atoms) {
        if (!a.active) continue;
        if (a.maxLife > 0) {
          a.age += dt;
          if (a.age >= a.maxLife) {
            if (a.oneShot) { a.active = false; a.alpha = 0; continue; }
            this.respawn(a, bones, boneCount);
          }
        }
        this.stepAtom(a, bones, boneCount, wind, time, dt);
      }
    }

    applyBlastImpulse(center, radius, dir, force) {
      const m = M();
      let d = m.norm(dir);
      if (m.len(d) < 0.5) d = { x: 0, y: -1 };
      for (const a of this.atoms) {
        if (!a.active) continue;
        const ox = a.pos.x - center.x, oy = a.pos.y - center.y;
        const dist = Math.sqrt(ox * ox + oy * oy);
        if (dist > radius) continue;
        const fall = 1.0 - dist / radius;
        const rx = dist > 1e-4 ? ox / dist : 0;
        const ry = dist > 1e-4 ? oy / dist : 0;
        const sx = d.x * 0.85 + rx * 0.55;
        const sy = d.y * 0.85 + ry * 0.55 - 0.45;
        const kq = force * fall * kBlastScale / a.mat.mass;
        a.vel.x += sx * kq;
        a.vel.y += sy * kq;
        a.heat = 1.0;
        if (a.mat.stiffness > 0) a.stun = kStunTime * (0.55 + 0.45 * fall);
        if (a.maxLife > 0 && a.age < a.maxLife * 0.35) a.age = a.maxLife * 0.35;
      }
    }
  }

  G.AtomWorld = AtomWorld;
})(typeof self !== 'undefined' ? self : globalThis);
