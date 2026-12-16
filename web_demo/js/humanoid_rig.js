// humanoid_rig.js — скелет духа-героя (зеркало src/phys/humanoid_rig.cpp):
// класс HumanoidRig (позы, хвост тумана, кадры шага).
(function (root) {
  'use strict';
  const G = (root.Glade = root.Glade || {});
  const M = () => G.M;
  const P = () => G.Pose;
  const kTailSeg = G.Pose.kTailSeg;
  const kStrikeDur = G.Pose.kStrikeDur;
  const RIG = { IDLE: 0, RUN: 1, STRIKE: 2, KNOCKBACK: 3 };
  const B = {
    PELVIS: 0, CHEST: 1, NECK: 2, HEAD: 3, UARM_L: 4, UARM_R: 5,
    FARM_L: 6, FARM_R: 7, THIGH_L: 8, THIGH_R: 9, SHIN_L: 10, SHIN_R: 11,
    TAIL0: 12, TAIL1: 13, TAIL2: 14, TAIL3: 15
  };
  const BONE_COUNT = 16;
  class HumanoidRig {
    constructor() {
      this.scale = 1.0;
      this.pos = { x: 0, y: 0 };
      this.vel = { x: 0, y: 0 };
      this.face = 1.0;
      this.state = RIG.IDLE;
      this.stateT = 0; this.idleT = 0; this.gait = 0;
      this.bodyAngle = 0; this.knockVel = { x: 0, y: 0 }; this.knockSpin = 0;
      this.runSpeed = 190.0; this.runMinX = 70.0; this.runMaxX = 450.0;
      this.boundMinX = 30.0; this.boundMaxX = 940.0;
      this.strikeU = 0; this.strikeArc = 0; this.strikeHit = false;
      this.stepL = false; this.stepR = false;
      this.plantedL = false; this.plantedR = false;
      this.hitFired = false; this.settledT = 0;
      this.tail = [{ x: 0, y: 0 }, { x: 0, y: 0 }, { x: 0, y: 0 }, { x: 0, y: 0 }];
      this.bones = [];
      for (let i = 0; i < BONE_COUNT; ++i) this.bones.push({ pos: { x: 0, y: 0 }, angle: 0 });
      this.reset({ x: 200, y: 0 });
    }

    reset(startPos) {
      this.pos = { x: startPos.x, y: startPos.y };
      this.vel = { x: 0, y: 0 };
      this.face = 1.0;
      this.state = RIG.IDLE;
      this.stateT = 0; this.idleT = 0; this.gait = 0;
      this.bodyAngle = 0;
      this.knockVel = { x: 0, y: 0 }; this.knockSpin = 0;
      this.strikeU = 0; this.strikeArc = 0; this.strikeHit = false;
      this.stepL = false; this.stepR = false;
      this.plantedL = false; this.plantedR = false;
      this.hitFired = false; this.settledT = 0;
      P().worldJoint(this, P().poseIdle(0));
      for (let i = 0; i < 4; ++i)
        this.tail[i] = { x: this.pos.x - (9.0 + kTailSeg * i) * this.scale,
                         y: this.pos.y + (2.0 + i) * this.scale };
      stepTail(this, { vec: { x: 0, y: 0 }, gust: 0 }, 0.0001, 0.0);
      P().fillBones(this);
    }

    setState(s) {
      this.state = s; this.stateT = 0; this.hitFired = false;
      this.strikeHit = false;
      if (s === RIG.STRIKE) { this.strikeU = 0; this.strikeArc = 0; }
      if (s !== RIG.RUN) this.vel = { x: 0, y: 0 };
      if (s !== RIG.KNOCKBACK) {
        this.bodyAngle = 0;
        this.knockVel = { x: 0, y: 0 }; this.knockSpin = 0; this.settledT = 0;
      }
    }

    applyKnockback(dir, force) {
      const m = M();
      let d = m.norm(dir);
      if (m.len(d) < 0.5) d = { x: 0, y: -1 };
      this.state = RIG.KNOCKBACK; this.stateT = 0;
      this.hitFired = true; this.strikeHit = false;
      this.vel = { x: 0, y: 0 };
      this.knockVel = { x: d.x * force, y: d.y * force - force * 0.85 };
      const spin = m.clampd(force * 0.0045, 0.8, 6.5);
      this.knockSpin = d.x >= 0 ? spin : -spin;
      if (Math.abs(d.x) < 0.15) this.knockSpin = spin * this.face;
      this.pos.y = Math.min(this.pos.y, -1.0);
      this.settledT = 0;
    }

    update(dt, wind, time) {
      const m = M();
      dt = m.clampd(dt, 0.0001, 0.05);
      this.stateT += dt; this.idleT += dt;
      this.stepL = false; this.stepR = false; this.strikeHit = false;
      let p;
      if (this.state === RIG.RUN) {
        this.pos.x += this.face * this.runSpeed * dt;
        if (this.pos.x > this.runMaxX) { this.pos.x = this.runMaxX; this.face = -1; }
        if (this.pos.x < this.runMinX) { this.pos.x = this.runMinX; this.face = 1; }
        this.gait += dt * (6.0 + this.runSpeed * 0.026);
        this.vel = { x: this.face * this.runSpeed, y: 0 };
        p = P().poseRun(this.gait);
      } else if (this.state === RIG.STRIKE) {
        this.strikeU = m.clampd(this.stateT / kStrikeDur, 0, 1);
        p = P().poseStrike(this.strikeU);
        this.strikeArc = p.arc || 0;
        if (!this.hitFired && this.strikeU >= 0.55) {
          this.hitFired = true; this.strikeHit = true;
        }
        if (this.stateT >= kStrikeDur) this.setState(RIG.IDLE);
      } else if (this.state === RIG.KNOCKBACK) {
        p = this.stepKnock(dt, time);
      } else {
        p = P().poseIdle(this.idleT);
      }
      P().worldJoint(this, p);
      P().rotateBody(this);
      stepTail(this, wind, dt, time);
      P().fillBones(this);
      P().detectSteps(this);
    }

    stepKnock(dt, time) {
      const m = M();
      this.knockVel.y += 1500.0 * dt;
      this.pos.x += this.knockVel.x * dt;
      this.pos.y += this.knockVel.y * dt;
      this.bodyAngle += this.knockSpin * dt;
      const ground = this.pos.y >= 0;
      if (ground) {
        this.pos.y = 0;
        if (this.knockVel.y > 85.0) {
          this.knockVel.y = -this.knockVel.y * 0.42;
          this.knockVel.x *= 0.70;
          this.knockSpin *= -0.55;
        } else {
          this.knockVel.y = 0;
          this.knockVel.x *= Math.exp(-5.5 * dt);
          this.knockSpin *= Math.exp(-6.5 * dt);
        }
      }
      if (this.pos.x < this.boundMinX) { this.pos.x = this.boundMinX; this.knockVel.x *= -0.4; }
      if (this.pos.x > this.boundMaxX) { this.pos.x = this.boundMaxX; this.knockVel.x *= -0.4; }
      const low = Math.abs(this.knockVel.x) < 32.0 && Math.abs(this.knockSpin) < 1.3;
      if (ground && low) {
        this.settledT += dt;
        this.bodyAngle = m.lerpd(this.bodyAngle, 0, 1 - Math.exp(-9.0 * dt));
      } else {
        this.settledT = 0;
      }
      if (this.settledT > 0.5 && Math.abs(this.bodyAngle) < 0.08) {
        this.bodyAngle = 0; this.knockVel = { x: 0, y: 0 }; this.knockSpin = 0;
        this.setState(RIG.IDLE);
      }
      return P().poseTumble(time);
    }
  }

  function stepTail(r, wind, dt, time) {
    const m = M();
    const s = r.scale, seg = kTailSeg * s;
    r.tail[0] = { x: r.pelvis.x - r.face * 9.0 * s, y: r.pelvis.y + 2.0 * s };
    for (let i = 1; i < 4; ++i) {
      const prev = r.tail[i - 1];
      const d = m.sub(r.tail[i], prev);
      const l = m.len(d);
      const dir = l > 1e-6 ? m.mul(d, 1 / l) : { x: -r.face, y: 0.3 };
      const rest = m.add(prev, m.mul(dir, seg));
      const wt = time * 2.6 + 0.5;
      const wave = { x: Math.sin(wt - i * 1.1) * 8.0 * s,
                     y: Math.cos(wt * 0.8 - i * 1.3) * 5.0 * s };
      const drift = { x: wind.vec.x * 0.05 * i + wave.x - r.face * 6.0 * s,
                      y: wind.vec.y * 0.05 * i + wave.y };
      const cur = { x: r.tail[i].x + drift.x * dt, y: r.tail[i].y + drift.y * dt };
      const k = 1 - Math.exp(-10.0 * dt);
      const p = { x: cur.x + (rest.x - cur.x) * k, y: cur.y + (rest.y - cur.y) * k };
      const nd = m.sub(p, prev);
      const nl = m.len(nd);
      r.tail[i] = nl > 1e-6 ? m.add(prev, m.mul(nd, seg / nl)) : rest;
    }
  }

  G.Rig = { HumanoidRig, RIG, B, BONE_COUNT };
})(typeof self !== 'undefined' ? self : globalThis);
