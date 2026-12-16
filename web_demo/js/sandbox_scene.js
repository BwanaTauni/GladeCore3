// sandbox_scene.js — общая сцена песочницы (зеркало sandbox_scene.cpp):
// герой-дух, трава, атомное дерево и монстр на одной земле; ветер, порыв,
// удар, отбрасывание, масштаб героя.
(function (root) {
  'use strict';
  const G = (root.Glade = root.Glade || {});
  const M = () => G.M;

  const kHeroX = 200.0, kTreeX = 600.0, kMonsterX = 800.0;

  function smooth01(t) {
    t = M().clampd(t, 0, 1);
    return t * t * (3 - 2 * t);
  }
  function dampTo(cur, target, rate, dt) {
    const k = 1 - Math.exp(-rate * dt);
    return { x: cur.x + (target.x - cur.x) * k, y: cur.y + (target.y - cur.y) * k };
  }

  class SandboxScene {
    constructor() {
      this.time = 0;
      this.gustT = 0;
      this.groundY = 0;
      this.wind = { vec: { x: 16, y: 0 }, gust: 0 };
      this.atoms = new (G.AtomWorld)(777);
      this.hero = new (G.Rig.HumanoidRig)();
      this.grass = new (G.GrassField)();
      this.tree = new (G.AtomicTree)();
      this.monster = new (G.AtomicMonster)();
      this.reset(1.0);
    }

    rebuildHeroAtoms() {
      this.atoms.reset(777);
      const rng = new (M().Rng)(99);
      G.Body.buildHumanoidAtoms(this.atoms, this.hero, rng);
      this.atoms.snapToBones(this.hero.bones, G.Rig.BONE_COUNT);
    }

    reset(heroScale) {
      const m = M();
      this.time = 0; this.gustT = 0;
      this.wind.vec = { x: 16, y: 0 };
      this.wind.gust = 0;
      this.hero.scale = m.clampd(heroScale, 0.35, 1.15);
      this.hero.reset({ x: kHeroX, y: 0 });
      this.hero.runMinX = 60.0;
      this.hero.runMaxX = 330.0 + 120.0 * this.hero.scale;
      this.rebuildHeroAtoms();
      this.grass.build(new (m.Rng)(31), 20.0, 990.0, 0.0, 1.0);
      this.tree.reset({ x: kTreeX, y: 0 }, 1.0, 4242);
      this.monster.reset({ x: kMonsterX, y: 0 }, 1.0, 9090);
    }

    setHeroScale(s) {
      const m = M();
      s = m.clampd(s, 0.35, 1.15);
      if (Math.abs(s - this.hero.scale) < 1e-6) return;
      this.hero.scale = s;
      this.hero.runMaxX = 330.0 + 120.0 * s;
      this.rebuildHeroAtoms();
    }

    setMode(state) {
      if (state === 0 || state === 1 || state === 2) this.hero.setState(state);
    }

    knockback() {
      const m = M();
      this.hero.applyKnockback({ x: 1.0, y: -0.35 }, 400.0);
      const c = { x: this.hero.pelvis.x,
                  y: this.hero.pelvis.y + 30.0 * this.hero.scale };
      this.atoms.applyBlastImpulse(c, 260.0 * this.hero.scale,
                                   { x: 1.0, y: -0.45 }, 380.0);
    }

    gust() {
      this.gustT = 1.0;
      this.tree.applyGust({ x: 1.0, y: 0.0 }, 520.0);
    }

    hitMonster() {
      const m = M();
      const at = this.monster.mesh.nodes[G.MonsterNodes.CHEST].pos;
      const dir = m.norm({ x: this.monster.face, y: -0.35 });
      this.monster.applyHit(at, dir, 640.0);
    }

    updateWind(dt) {
      const m = M();
      this.gustT = m.clampd(this.gustT - dt * 1.15, 0, 1);
      const g = smooth01(this.gustT);
      const base = 16.0 + 10.0 * Math.sin(this.time * 0.7) +
                   6.0 * Math.sin(this.time * 1.3);
      this.wind.vec = { x: base + g * 150.0, y: 0 };
      this.wind.gust = g;
    }

    handleSteps() {
      const r = 34.0 * this.hero.scale;
      if (this.hero.stepL)
        this.grass.crushAt(this.hero.footL.x, r, this.hero.face, 0.95);
      if (this.hero.stepR)
        this.grass.crushAt(this.hero.footR.x, r, this.hero.face, 0.95);
    }

    handleStrike() {
      if (!this.hero.strikeHit) return;
      const m = M();
      const s = this.hero.scale;
      const dir = m.norm({ x: this.hero.face, y: 0.42 });
      const c = m.add(this.hero.handR, m.mul(dir, 26.0 * s));
      this.atoms.applyBlastImpulse(c, 110.0 * s, dir, 24.0);
      this.grass.blast(c, 170.0 * s, dir, 320.0);
      const treeDist = Math.abs(c.x - this.tree.base.x);
      if (treeDist < 150.0 * s) this.tree.applyHit(c, dir, 420.0);
      const mchest = this.monster.mesh.nodes[G.MonsterNodes.CHEST].pos;
      if (m.len(m.sub(c, mchest)) < 230.0 * s ||
          Math.abs(c.x - this.monster.pos.x) < 140.0 * s)
        this.monster.applyHit(c, dir, 520.0);
    }

    step(dt) {
      const m = M();
      dt = m.clampd(dt, 0.0001, 0.05);
      this.time += dt;
      this.updateWind(dt);
      this.hero.update(dt, this.wind, this.time);
      this.handleSteps();
      this.handleStrike();
      this.atoms.groundY = this.groundY;
      this.atoms.step(dt, this.hero.bones, G.Rig.BONE_COUNT, this.wind, this.time);
      this.grass.step(dt, this.wind, this.time);
      this.tree.step(dt, this.wind, this.time);
      this.monster.step(dt, this.wind, this.time);
    }
  }

  G.SandboxScene = SandboxScene;
})(typeof self !== 'undefined' ? self : globalThis);
