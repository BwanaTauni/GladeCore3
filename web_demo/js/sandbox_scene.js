// sandbox_scene.js — общая сцена песочницы (зеркало sandbox_scene.cpp):
// герой-дух, трава, атомное дерево и монстр на одной земле; ветер, порыв,
// комбо из трёх ударов, рывок с ударом, hitstop, тряска и слежение камеры.
(function (root) {
  'use strict';
  const G = (root.Glade = root.Glade || {});
  const M = () => G.M;
  const R = () => G.Rig.RIG;

  const kHeroX = 140.0, kTreeX = 330.0, kMonsterX = 470.0;
  const kHeroBack = 30.0, kHeroFar = 560.0, kStopGap = 68.0;
  const kHitstop = 0.055, kShakeDecay = 5.5;

  function smooth01(t) {
    t = M().clampd(t, 0, 1);
    return t * t * (3 - 2 * t);
  }
  function heatAtoms(list, at, radius) {
    for (const a of list) {
      if (!a.active && a.alpha <= 0.0) continue;
      const dx = a.pos.x - at.x, dy = a.pos.y - at.y;
      if (Math.sqrt(dx * dx + dy * dy) < radius) a.heat = Math.max(a.heat, 1.0);
    }
  }

  class SandboxScene {
    constructor() {
      this.time = 0; this.gustT = 0; this.groundY = 0;
      this.hitstopTimer = 0; this.cameraShake = 0;
      this.camX = kHeroX + 30.0;
      this.impactPoint = { x: 0, y: 0 }; this.impactRadius = 0;
      this.dashHitDone = false; this.dashTreeDone = false;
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
      this.hitstopTimer = 0; this.cameraShake = 0;
      this.camX = kHeroX + 30.0;
      this.dashHitDone = false; this.dashTreeDone = false;
      this.wind.vec = { x: 16, y: 0 };
      this.wind.gust = 0;
      this.hero.scale = m.clampd(heroScale, 0.35, 1.15);
      this.hero.reset({ x: kHeroX, y: 0 });
      this.hero.boundMinX = kHeroBack;
      this.hero.boundMaxX = kHeroFar;
      this.hero.runMinX = 60.0;
      this.hero.runMaxX = kMonsterX - kStopGap * this.hero.scale;
      this.rebuildHeroAtoms();
      this.grass.build(new (m.Rng)(31), 16.0, 620.0, 0.0, 1.0);
      this.tree.reset({ x: kTreeX, y: 0 }, 1.0, 4242);
      this.monster.reset({ x: kMonsterX, y: 0 }, 1.0, 9090);
    }

    setHeroScale(s) {
      const m = M();
      s = m.clampd(s, 0.35, 1.15);
      if (Math.abs(s - this.hero.scale) < 1e-6) return;
      this.hero.scale = s;
      this.hero.runMaxX = kMonsterX - kStopGap * s;
      this.rebuildHeroAtoms();
    }

    setMode(state) {
      if (state === 0 || state === 1) this.hero.setState(state);
      if (state === 2) this.comboStrike();
    }

    comboStrike() {
      if (this.hero.state === R().KNOCKBACK) return;
      this.hero.requestStrike();
    }

    dash() {
      if (this.hero.state === R().KNOCKBACK) return;
      this.dashHitDone = false; this.dashTreeDone = false;
      this.hero.face = 1.0;
      this.hero.startDash();
    }

    knockback() {
      this.hero.applyKnockback({ x: 1.0, y: -0.35 }, 400.0);
      const c = { x: this.hero.pelvis.x,
        y: this.hero.pelvis.y + 30.0 * this.hero.scale };
      this.atoms.applyBlastImpulse(c, 260.0 * this.hero.scale,
        { x: 1.0, y: -0.45 }, 380.0);
      this.triggerHitstop(kHitstop, 0.8, c, 150.0 * this.hero.scale);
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
      this.cameraShake = Math.max(this.cameraShake, 0.55);
    }

    triggerHitstop(seconds, shake, at, radius) {
      this.hitstopTimer = Math.max(this.hitstopTimer, seconds);
      this.cameraShake = Math.max(this.cameraShake, shake);
      this.impactPoint = at;
      this.impactRadius = radius;
    }

    spikeHeat() {
      heatAtoms(this.atoms.atoms, this.impactPoint, this.impactRadius);
      heatAtoms(this.monster.mesh.atoms, this.impactPoint, this.impactRadius * 0.8);
      heatAtoms(this.monster.mesh.aura, this.impactPoint, this.impactRadius * 0.8);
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

    updateCamera(dt) {
      const m = M();
      this.cameraShake = Math.max(0, this.cameraShake - dt * kShakeDecay);
      const target = m.clampd(this.hero.pos.x + 60.0, 200.0, 330.0);
      this.camX += (target - this.camX) * (1.0 - Math.exp(-3.2 * dt));
    }

    handleSteps() {
      const r = 34.0 * this.hero.scale;
      if (this.hero.stepL)
        this.grass.crushAt(this.hero.footL.x, r, this.hero.face, 0.95);
      if (this.hero.stepR)
        this.grass.crushAt(this.hero.footR.x, r, this.hero.face, 0.95);
    }

    handleDashContact() {
      if (this.hero.state !== R().DASH) return;
      const m = M();
      const s = this.hero.scale;
      if (!this.dashTreeDone && Math.abs(this.hero.pos.x + this.hero.face * 24.0 * s -
          this.tree.base.x) < 34.0 * s) {
        this.dashTreeDone = true;
        const at = { x: this.tree.base.x, y: -this.tree.trunkH * 0.55 * this.tree.scale };
        this.tree.applyHit(at, { x: this.hero.face, y: -0.22 }, 420.0);
        this.grass.blast(at, 110.0, { x: this.hero.face, y: -0.2 }, 240.0);
        this.triggerHitstop(kHitstop * 0.75, 0.55, at, 90.0 * s);
      }
      if (this.dashHitDone) return;
      if (this.hero.pos.x > this.monster.pos.x) return;
      if (Math.abs(this.hero.pos.x - this.monster.pos.x) > kStopGap * s + 14.0) return;
      this.dashHitDone = true;
      const chest = this.monster.mesh.nodes[G.MonsterNodes.CHEST].pos;
      const dir = m.norm({ x: this.hero.face, y: -0.22 });
      const at = { x: chest.x - 10.0, y: chest.y + 40.0 };
      this.monster.applyHit(at, dir, 460.0);
      this.grass.blast(at, 130.0, dir, 260.0);
      this.triggerHitstop(kHitstop, 0.7, at, 110.0 * s);
    }

    handleStrike() {
      if (!this.hero.strikeHit) return;
      const m = M();
      const s = this.hero.scale;
      const step = this.hero.comboIndex;
      const dir = step === 1 ? m.norm({ x: this.hero.face * 0.55, y: -0.85 })
        : m.norm({ x: this.hero.face, y: step === 2 ? 0.75 : 0.42 });
      const c = m.add(this.hero.handR, m.mul(dir, 26.0 * s));
      const force = step === 0 ? 24.0 : (step === 1 ? 30.0 : 40.0);
      this.atoms.applyBlastImpulse(c, (110.0 + 10.0 * step) * s, dir, force);
      this.grass.blast(c, (150.0 + 15.0 * step) * s, dir, 320.0 + 40.0 * step);
      let heavy = false;
      if (Math.abs(c.x - this.tree.base.x) < 48.0 * s &&
          c.y > -this.tree.trunkH * s) {
        this.tree.applyHit(c, dir, 380.0 + 80.0 * step);
        heavy = true;
      }
      const mchest = this.monster.mesh.nodes[G.MonsterNodes.CHEST].pos;
      const md = m.len(m.sub(c, mchest));
      if (md < 96.0 * s || Math.abs(c.x - this.monster.pos.x) < 52.0 * s) {
        this.monster.applyHit(c, dir, 420.0 + 90.0 * step);
        heavy = true;
      }
      if (heavy) this.triggerHitstop(kHitstop, 0.75 + 0.1 * step, c, 95.0 * s);
      else this.cameraShake = Math.max(this.cameraShake, 0.25);
    }

    step(dt) {
      const m = M();
      dt = m.clampd(dt, 0.0001, 0.05);
      if (this.hitstopTimer > 0) {
        this.hitstopTimer = Math.max(0, this.hitstopTimer - dt);
        this.spikeHeat();
        this.cameraShake = Math.max(0, this.cameraShake - dt * kShakeDecay * 0.5);
        return;
      }
      this.time += dt;
      this.updateWind(dt);
      this.updateCamera(dt);
      this.hero.update(dt, this.wind, this.time);
      this.hero.emitSlashArc(this.atoms);
      if (this.hero.state !== R().KNOCKBACK)
        this.hero.pos.x = Math.min(this.hero.pos.x,
          this.monster.pos.x - kStopGap * this.hero.scale);
      this.handleSteps();
      this.handleDashContact();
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
