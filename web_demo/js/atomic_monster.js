// atomic_monster.js — громила из ~260 тёмных и угольных атомов (зеркало
// atomic_monster.cpp): 9 костей, дыхание, отшатывание, разлёт плоти.
(function (root) {
  'use strict';
  const G = (root.Glade = root.Glade || {});
  const M = () => G.M;

  const N = { PELVIS: 0, CHEST: 1, HEAD: 2, SHOULDER_L: 3, SHOULDER_R: 4,
              ARM_L: 5, ARM_R: 6, FOOT_L: 7, FOOT_R: 8, COUNT: 9 };
  const kRecoilDecay = 2.6, kFlashDecay = 1.15, kFlashWeaken = 0.9;

  function monsterPt(base, face, scale, x, y) {
    return { x: base.x + face * x * scale, y: base.y + y * scale };
  }

  function disc(rng, rx, ry) {
    const a = rng.f01() * M().TAU;
    const r = Math.sqrt(rng.f01());
    return { x: Math.cos(a) * r * rx, y: Math.sin(a) * r * ry };
  }

  class AtomicMonster {
    constructor() {
      this.scale = 1.0;
      this.pos = { x: 780, y: 0 };
      this.face = -1.0;
      this.breath = 0;
      this.recoil = 0;
      this.flash = 0;
      this.hitCount = 0;
      this.mesh = new (G.AtomicMesh)(9090);
      this.matCore = G.Mat.presets.monsterCore;
      this.matAura = G.Mat.presets.monsterAura;
    }

    reset(pos, monsterScale, seed) {
      this.pos = { x: pos.x, y: pos.y };
      this.scale = monsterScale;
      this.breath = 0; this.recoil = 0; this.flash = 0; this.hitCount = 0;
      this.mesh = new (G.AtomicMesh)(seed);
      this.mesh.nodeCount = N.COUNT;
      this.layoutNodes(0);
      this.buildBody();
    }

    layoutNodes(time) {
      const s = this.scale, f = this.face;
      const br = Math.sin(time * 1.5 + this.breath) * 4.0 * s;
      const hunch = this.recoil * 0.22;
      const lean = -f * hunch;
      const base = { x: this.pos.x + f * this.recoil * 26.0 * s, y: this.pos.y };
      const nd = this.mesh.nodes;
      const put = (id, x, y) => { nd[id] = { pos: monsterPt(base, f, s, x, y), angle: 0 }; };
      put(N.PELVIS, 0.0, -70.0);
      put(N.CHEST, 6.0 + lean * 60.0, -136.0 - br);
      put(N.HEAD, 34.0 + lean * 90.0, -158.0 - br);
      put(N.SHOULDER_L, -30.0 + lean * 50.0, -128.0 - br);
      put(N.SHOULDER_R, 44.0 + lean * 60.0, -124.0 - br);
      const armL = Math.sin(time * 1.3 + 1.0) * 6.0 * s;
      const armR = Math.sin(time * 1.3 + 2.4) * 6.0 * s;
      put(N.ARM_L, -48.0, -58.0 + armL);
      put(N.ARM_R, 72.0 + lean * 30.0, -50.0 + armR);
      put(N.FOOT_L, -30.0, 0.0);
      put(N.FOOT_R, 32.0, 0.0);
    }

    buildBody() {
      const mesh = this.mesh;
      const rng = mesh.rng;
      const core = this.matCore;
      const puff = (node, n, rx, ry, c) => {
        for (let i = 0; i < n; ++i) {
          const off = disc(rng, rx, ry);
          mesh.addBody(node, { x: off.x + c.x, y: off.y + c.y }, core);
        }
      };
      puff(N.CHEST, 54, 44.0, 34.0, { x: 0, y: 6.0 });
      puff(N.PELVIS, 30, 34.0, 20.0, { x: 0, y: -8.0 });
      puff(N.HEAD, 22, 22.0, 18.0, { x: 0, y: -4.0 });
      puff(N.SHOULDER_L, 16, 18.0, 16.0, { x: 0, y: 0 });
      puff(N.SHOULDER_R, 16, 18.0, 16.0, { x: 0, y: 0 });
      for (let i = 0; i < 18; ++i)
        mesh.addBody(N.ARM_L, { x: rng.range(-12, 12), y: rng.range(-46, 34) }, core);
      for (let i = 0; i < 18; ++i)
        mesh.addBody(N.ARM_R, { x: rng.range(-12, 12), y: rng.range(-46, 34) }, core);
      for (let i = 0; i < 13; ++i)
        mesh.addBody(N.FOOT_L, { x: rng.range(-16, 16), y: rng.range(-34, -4) }, core);
      for (let i = 0; i < 13; ++i)
        mesh.addBody(N.FOOT_R, { x: rng.range(-16, 16), y: rng.range(-34, -4) }, core);
      const nodes = [N.CHEST, N.HEAD, N.SHOULDER_L, N.SHOULDER_R, N.ARM_R];
      for (let i = 0; i < 60; ++i) mesh.addAura(nodes[i % 5], this.matAura);
      mesh.snapAll();
    }

    applyHit(hitPoint, dir, force) {
      const m = M();
      let d = m.norm(dir);
      if (m.len(d) < 0.5) d = { x: -this.face, y: 0 };
      this.recoil = m.clampd(this.recoil + 0.45 + force * 0.0016, 0, 1);
      this.flash = m.clampd(this.flash + 0.55 + force * 0.0030, 0, 1);
      ++this.hitCount;
      this.mesh.blast(hitPoint, 120.0 * this.scale, d, force * 0.85);
    }

    step(dt, wind, time) {
      const m = M();
      dt = m.clampd(dt, 0.0001, 0.05);
      this.recoil = m.clampd(this.recoil - dt * kRecoilDecay * (0.25 + this.recoil), 0, 1);
      this.flash = m.clampd(this.flash - dt * kFlashDecay * (0.35 + (1.0 - this.flash)), 0, 1);
      this.layoutNodes(time);
      this.mesh.step(dt, wind, time, this.flash * kFlashWeaken);
    }
  }

  G.MonsterNodes = N;
  G.AtomicMonster = AtomicMonster;
})(typeof self !== 'undefined' ? self : globalThis);
