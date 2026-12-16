// atomic_mesh.js — костяная сетка крупного существа (зеркало atomic_mesh.cpp):
// пружинные атомы плоти, мигающая аура, ударная волна и перепривязка.
(function (root) {
  'use strict';
  const G = (root.Glade = root.Glade || {});
  const M = () => G.M;

  class AtomicMesh {
    constructor(seed) {
      this.atoms = [];
      this.aura = [];
      this.nodes = [];
      for (let i = 0; i < 32; ++i) this.nodes.push({ pos: { x: 0, y: 0 }, angle: 0 });
      this.nodeCount = 0;
      this.rng = new (M().Rng)(seed === undefined ? 777 : seed);
    }

    clampNode(id) {
      if (id < 0) return 0;
      return id >= this.nodeCount ? this.nodeCount - 1 : id;
    }

    addBody(node, local, mat) {
      const m = M();
      const n = this.nodes[this.clampNode(node)];
      const a = {
        pos: m.add(n.pos, m.rotate(local, n.angle)), vel: { x: 0, y: 0 },
        anchorOffset: local, boneId: node, mat: mat, age: 0, maxLife: 0,
        size: 0, alpha: 0, heat: mat.roleTag === 8 ? 0.9 : 0.0,
        phase: this.rng.f01() * m.TAU,
        baseSize: this.rng.range(mat.minSize, mat.maxSize),
        baseAlpha: this.rng.range(mat.minAlpha, mat.maxAlpha), active: true
      };
      a.size = a.baseSize; a.alpha = a.baseAlpha;
      this.atoms.push(a);
      return a;
    }

    addAura(node, mat) {
      const m = M();
      const n = this.nodes[this.clampNode(node)];
      const a = {
        pos: { x: 0, y: 0 }, vel: { x: 0, y: 0 }, anchorOffset: { x: 0, y: 0 },
        boneId: node, mat: mat, age: 0, maxLife: 0, size: 0, alpha: 0,
        heat: 0.95, phase: this.rng.f01() * m.TAU,
        baseSize: 0, baseAlpha: 0, active: true
      };
      a.maxLife = this.rng.range(mat.minLife, mat.maxLife);
      a.age = this.rng.range(0, a.maxLife);
      a.baseSize = this.rng.range(mat.minSize, mat.maxSize);
      a.baseAlpha = this.rng.range(mat.minAlpha, mat.maxAlpha);
      a.size = a.baseSize; a.alpha = a.baseAlpha;
      a.anchorOffset = { x: this.rng.range(-1, 1) * 26.0,
                         y: this.rng.range(-1, 1) * 12.0 };
      a.pos = m.add(n.pos, a.anchorOffset);
      a.vel = { x: this.rng.range(-8, 8), y: this.rng.range(-20, 0) };
      this.aura.push(a);
    }

    anchorOf(a) {
      const n = this.nodes[this.clampNode(a.boneId)];
      return M().add(n.pos, M().rotate(a.anchorOffset, n.angle));
    }

    snapAll() {
      for (const a of this.atoms) {
        a.pos = this.anchorOf(a);
        a.vel = { x: 0, y: 0 };
      }
      for (const a of this.aura) {
        a.pos = M().add(this.anchorOf(a), M().mul(a.anchorOffset, 0.3));
        a.vel = { x: 0, y: 0 };
      }
    }

    step(dt, wind, time, flash) {
      const m = M();
      dt = m.clampd(dt, 0.0001, 0.05);
      const weaken = 1.0 - 0.72 * m.clampd(flash, 0, 1);
      for (const a of this.atoms) {
        const target = m.add(this.anchorOf(a),
          { x: Math.sin(time * 2.4 + a.phase) * 1.6, y: 0 });
        const k = a.mat.stiffness * weaken;
        const acc = {
          x: (target.x - a.pos.x) * k - a.vel.x * a.mat.damping,
          y: (target.y - a.pos.y) * k - a.vel.y * a.mat.damping
        };
        acc.x += wind.vec.x * a.mat.windSensitivity * 0.7;
        acc.y += wind.vec.y * a.mat.windSensitivity * 0.7;
        const c = m.curl2(a.pos.x * 0.02 + a.phase, a.pos.y * 0.02 + time * 0.1,
                          0x3C0DE);
        acc.x += c.x * a.mat.turbulence * 24.0 * (1.0 + 2.0 * flash);
        acc.y += c.y * a.mat.turbulence * 24.0 * (1.0 + 2.0 * flash);
        a.vel.x += acc.x * dt; a.vel.y += acc.y * dt;
        a.pos.x += a.vel.x * dt; a.pos.y += a.vel.y * dt;
        if (a.pos.y > 0) {
          a.pos.y = 0;
          if (a.vel.y > 0) a.vel.y = -a.vel.y * 0.3;
          a.vel.x *= 0.72;
        }
        a.heat = m.clampd(a.heat - dt * 1.1, 0, 1);
      }
      const speedUp = 1.0 + 2.4 * flash;
      for (const a of this.aura) {
        a.age += dt * speedUp;
        if (a.age >= a.maxLife) {
          a.age = 0;
          a.maxLife = this.rng.range(a.mat.minLife, a.mat.maxLife);
          a.pos = m.add(this.anchorOf(a),
            { x: this.rng.range(-56, 56), y: this.rng.range(-40, 20) });
          a.vel = { x: this.rng.range(-10, 10), y: this.rng.range(-24, -4) };
        }
        const k = a.mat.stiffness * 0.6;
        const acc = {
          x: (this.anchorOf(a).x - a.pos.x) * k - a.vel.x * a.mat.damping,
          y: (this.anchorOf(a).y - a.pos.y) * k - a.vel.y * a.mat.damping -
             a.mat.buoyancy * 0.35
        };
        acc.x += wind.vec.x * a.mat.windSensitivity * 0.8;
        acc.y += wind.vec.y * a.mat.windSensitivity * 0.8;
        a.vel.x += acc.x * dt; a.vel.y += acc.y * dt;
        a.pos.x += a.vel.x * dt; a.pos.y += a.vel.y * dt;
        const t = m.clampd(a.age / a.maxLife, 0, 1);
        let fade = 1.0;
        if (t < 0.2) fade = t / 0.2;
        else if (t > 0.6) fade = (1.0 - t) / 0.4;
        a.alpha = a.baseAlpha * m.clampd(fade, 0, 1);
        a.size = a.baseSize * (0.8 + 0.45 * t);
        a.heat = m.clampd(0.9 - 0.35 * t + 0.2 * flash, 0, 1);
      }
    }

    blast(center, radius, dir, force) {
      const m = M();
      const d = m.norm(dir);
      for (const a of this.atoms) {
        const ox = a.pos.x - center.x, oy = a.pos.y - center.y;
        const dist = Math.sqrt(ox * ox + oy * oy);
        if (dist > radius) continue;
        const fall = 1.0 - dist / radius;
        const rx = dist > 1e-4 ? ox / dist : 0;
        const ry = dist > 1e-4 ? oy / dist : 0;
        const k = force * fall * 0.85 / a.mat.mass;
        a.vel.x += (d.x * 0.75 + rx * 0.7) * k;
        a.vel.y += (d.y * 0.75 + ry * 0.7 - 0.35) * k;
        a.heat = 1.0;
      }
      for (const a of this.aura) {
        const ox = a.pos.x - center.x, oy = a.pos.y - center.y;
        const dist = Math.sqrt(ox * ox + oy * oy);
        if (dist > radius * 1.2) continue;
        const fall = 1.0 - dist / (radius * 1.2);
        const k = force * fall * 1.2;
        a.vel.x += d.x * 0.8 * k;
        a.vel.y += (d.y * 0.8 - 0.5) * k;
        a.heat = 1.0;
      }
    }
  }

  G.AtomicMesh = AtomicMesh;
})(typeof self !== 'undefined' ? self : globalThis);
