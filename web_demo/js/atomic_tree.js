// atomic_tree.js — атомное дерево (зеркало src/phys/atomic_tree.cpp): ствол из
// узлов с пружинами наклона/изгиба, 160 листовых атомов, осыпающаяся листва.
(function (root) {
  'use strict';
  const G = (root.Glade = root.Glade || {});
  const M = () => G.M;

  const kTrunkNodes = 6;
  const kLeafAtoms = 160;
  const kShedMax = 96;
  const kLeanSpring = 34.0, kLeanDamp = 3.4;
  const kBendSpring = 22.0, kBendDamp = 2.6;
  const kGravity = 420.0, kLeafDrag = 1.4;
  const kShedChance = 1.15;

  class AtomicTree {
    constructor() {
      this.base = { x: 600, y: 0 };
      this.scale = 1.0;
      this.trunkH = 150.0;
      this.lean = 0; this.leanVel = 0;
      this.bend = 0; this.bendVel = 0;
      this.sway = 0; this.hitFlash = 0;
      this.node = [];
      for (let i = 0; i < kTrunkNodes; ++i) this.node.push({ x: 0, y: 0 });
      this.leafBone = { pos: { x: 0, y: 0 }, angle: 0 };
      this.shed = [];
      for (let i = 0; i < kShedMax; ++i) this.shed.push(this.blankShed());
      this.leafCount = 0;
      this.leaves = [];
      this.rng = new (M().Rng)(4242);
      this.matWood = G.Mat.presets.treeWood;
      this.matLeaf = G.Mat.presets.treeLeaf;
    }

    blankShed() {
      return { pos: { x: 0, y: 0 }, vel: { x: 0, y: 0 }, size: 2, alpha: 1,
               age: 0, life: 2.4, phase: 0, active: false };
    }

    crown() {
      const s = this.scale;
      return { x: this.base.x + Math.sin(this.lean) * this.trunkH * s,
               y: this.base.y - Math.cos(this.lean) * this.trunkH * s };
    }

    reset(pos, treeScale, seed) {
      this.base = { x: pos.x, y: pos.y };
      this.scale = treeScale;
      this.rng = new (M().Rng)(seed);
      this.lean = 0; this.leanVel = 0; this.bend = 0; this.bendVel = 0;
      this.sway = this.rng.f01() * M().TAU;
      this.hitFlash = 0;
      this.leafCount = 0;
      for (const s of this.shed) s.active = false;
      for (let i = 0; i < kTrunkNodes; ++i) {
        const t = i / (kTrunkNodes - 1);
        this.node[i] = { x: this.base.x, y: this.base.y - this.trunkH * treeScale * t };
      }
      this.buildLeaves();
    }

    buildLeaves() {
      const m = M();
      this.leaves.length = 0;
      this.leafCount = 0;
      const top = this.crown();
      this.leafBone = { pos: top, angle: 0 };
      const rx = 62.0 * this.scale, ry = 44.0 * this.scale;
      const mat = this.matLeaf;
      for (let i = 0; i < kLeafAtoms; ++i) {
        const ang = this.rng.f01() * m.TAU;
        const r = Math.sqrt(this.rng.f01());
        const off = { x: Math.cos(ang) * r * rx,
                      y: Math.sin(ang) * r * ry - 18.0 * this.scale };
        this.leaves.push({
          pos: m.add(top, off), vel: { x: 0, y: 0 }, anchorOffset: off,
          mat: mat, phase: this.rng.f01() * m.TAU,
          baseSize: this.rng.range(mat.minSize, mat.maxSize) * this.scale,
          size: 0, baseAlpha: this.rng.range(mat.minAlpha, mat.maxAlpha),
          alpha: 0
        });
        const a = this.leaves[this.leaves.length - 1];
        a.size = a.baseSize; a.alpha = a.baseAlpha;
        ++this.leafCount;
      }
    }

    applyHit(hitPoint, dir, force) {
      const m = M();
      const d = m.norm(dir);
      const arm = m.clampd(m.len(m.sub(hitPoint, this.base)) /
                           (this.trunkH * this.scale + 1.0), 0.2, 1.2);
      this.leanVel += d.x * force * 0.010 * arm;
      this.bendVel += d.x * force * 0.006 * arm;
      this.hitFlash = 1.0;
      const drop = Math.max(0, Math.min(16, Math.floor(m.clampd(force * 0.02, 2.0, 16.0))));
      for (let k = 0; k < drop; ++k) {
        for (const s of this.shed) {
          if (s.active) continue;
          const ang = this.rng.f01() * m.TAU;
          s.pos = m.add(this.crown(), { x: Math.cos(ang) * 52.0 * this.scale,
                                        y: Math.sin(ang) * 30.0 * this.scale });
          s.vel = { x: d.x * force * 0.20 + this.rng.range(-26.0, 26.0),
                    y: this.rng.range(-90.0, -30.0) };
          s.size = this.rng.range(this.matLeaf.minSize, this.matLeaf.maxSize) * this.scale;
          s.alpha = this.rng.range(0.6, 0.95);
          s.age = 0;
          s.life = this.rng.range(1.8, 3.4);
          s.phase = this.rng.f01() * m.TAU;
          s.active = true;
          break;
        }
      }
    }

    applyGust(dir, force) {
      const m = M();
      const d = m.norm(dir);
      this.leanVel += d.x * force * 0.0028;
      this.bendVel += d.x * force * 0.0042;
    }

    shedOne(windX) {
      for (const s of this.shed) {
        if (s.active) continue;
        s.pos = { x: this.crown().x + this.rng.range(-1, 1) * 52.0 * this.scale,
                  y: this.crown().y + this.rng.range(-1, 1) * 28.0 * this.scale };
        s.vel = { x: windX * 0.5 + this.rng.range(-16.0, 16.0),
                  y: this.rng.range(-40.0, -8.0) };
        s.size = this.rng.range(this.matLeaf.minSize, this.matLeaf.maxSize) * this.scale;
        s.alpha = this.rng.range(0.6, 0.95);
        s.age = 0;
        s.life = this.rng.range(1.6, 3.0);
        s.phase = this.rng.f01() * M().TAU;
        s.active = true;
        return;
      }
    }

    stepLeaves(dt, wind, time) {
      const m = M();
      const gustK = 1.0 + 3.0 * wind.gust;
      for (const a of this.leaves) {
        const target = m.add(this.leafBone.pos,
                             m.rotate(a.anchorOffset, this.leafBone.angle));
        const acc = {
          x: (target.x - a.pos.x) * a.mat.stiffness - a.vel.x * a.mat.damping,
          y: (target.y - a.pos.y) * a.mat.stiffness - a.vel.y * a.mat.damping
        };
        acc.x += wind.vec.x * a.mat.windSensitivity * 0.9 * gustK;
        acc.y += wind.vec.y * a.mat.windSensitivity * 0.9 * gustK;
        const c = m.curl2(a.pos.x * 0.02, a.pos.y * 0.02 + time * 0.13, 0x7A11);
        acc.x += c.x * a.mat.turbulence * 32.0;
        acc.y += c.y * a.mat.turbulence * 32.0;
        a.vel.x += acc.x * dt; a.vel.y += acc.y * dt;
        a.pos.x += a.vel.x * dt; a.pos.y += a.vel.y * dt;
      }
      const p = kShedChance * gustK * dt;
      if (this.rng.f01() < p) this.shedOne(wind.vec.x);
      if (this.rng.f01() < p * 0.5) this.shedOne(wind.vec.x);
    }

    stepShed(dt, wind) {
      for (const s of this.shed) {
        if (!s.active) continue;
        s.age += dt;
        s.vel.x += wind.vec.x * 0.9 * dt;
        s.vel.y += (kGravity - s.vel.y * kLeafDrag) * dt;
        s.vel.x += Math.sin(s.age * 6.5 + s.phase) * 30.0 * dt;
        s.pos.x += s.vel.x * dt; s.pos.y += s.vel.y * dt;
        if (s.pos.y >= 0) {
          s.pos.y = 0;
          s.vel = { x: 0, y: 0 };
          s.alpha -= dt * 0.85;
        }
        if (s.age >= s.life || s.alpha <= 0.02) s.active = false;
      }
    }

    step(dt, wind, time) {
      const m = M();
      dt = m.clampd(dt, 0.0001, 0.05);
      const s = this.scale;
      const leanTarget = m.clampd(wind.vec.x * 0.0018 * (1.0 + 2.2 * wind.gust),
                                  -0.34, 0.34);
      const accL = (leanTarget - this.lean) * kLeanSpring - this.leanVel * kLeanDamp;
      this.leanVel += accL * dt;
      this.lean += this.leanVel * dt;
      this.lean = m.clampd(this.lean, -0.42, 0.42);
      const bendT = Math.sin(time * 2.1 + this.sway) * 0.05 * (1.0 + wind.gust);
      const accB = (bendT - this.bend) * kBendSpring - this.bendVel * kBendDamp;
      this.bendVel += accB * dt;
      this.bend += this.bendVel * dt;
      for (let i = 0; i < kTrunkNodes; ++i) {
        const t = i / (kTrunkNodes - 1);
        const ang = this.lean * (0.35 + 0.65 * t) + this.bend * t * t;
        const l = this.trunkH * s * t;
        this.node[i] = { x: this.base.x + Math.sin(ang) * l,
                         y: this.base.y - Math.cos(ang) * l };
      }
      this.leafBone.pos = this.node[kTrunkNodes - 1];
      this.leafBone.angle = this.lean * 0.8 + this.bend;
      this.stepLeaves(dt, wind, time);
      this.stepShed(dt, wind);
      this.hitFlash -= dt * 2.6;
      if (this.hitFlash < 0) this.hitFlash = 0;
    }
  }

  G.AtomicTree = AtomicTree;
})(typeof self !== 'undefined' ? self : globalThis);
