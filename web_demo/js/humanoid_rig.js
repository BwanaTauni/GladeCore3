// humanoid_rig.js — скелет духа-героя (зеркало src/phys/humanoid_rig.cpp):
// стойка, бег, комбо, рывок, отбрасывание и плавный возврат домой.
(function (root) {
  'use strict';
  const G = (root.Glade = root.Glade || {});
  const M = () => G.M;
  const P = () => G.Pose;
  const L = () => G.PoseLib;
  const kTailSeg = G.Pose.kTailSeg;
  const RIG = { IDLE: 0, RUN: 1, STRIKE: 2, KNOCKBACK: 3, DASH: 4 };
  const B = { PELVIS: 0, CHEST: 1, NECK: 2, HEAD: 3, UARM_L: 4, UARM_R: 5,
    FARM_L: 6, FARM_R: 7, THIGH_L: 8, THIGH_R: 9, SHIN_L: 10, SHIN_R: 11,
    TAIL0: 12, TAIL1: 13, TAIL2: 14, TAIL3: 15 };
  const BONE_COUNT = 16;
  const kStrikeDur = 0.46, kDashDur = 0.34, kDashVel = 1350.0;
  const kLungeDrag = 9.0, kKnockGravity = 1500.0, kReturnDur = 0.28;
  const kJoltDur = 0.04, kArcSparks = 24;
  function easeOutCubic(t) { const u = 1 - M().clampd(t, 0, 1); return 1 - u * u * u; }
  class HumanoidRig {
    constructor() {
      this.scale = 1.0; this.pos = { x: 0, y: 0 };
      this.vel = { x: 0, y: 0 }; this.face = 1.0;
      this.state = RIG.IDLE; this.stateT = 0; this.idleT = 0; this.gait = 0;
      this.bodyAngle = 0; this.knockVel = { x: 0, y: 0 }; this.knockSpin = 0;
      this.runSpeed = 190.0; this.runMinX = 70.0; this.runMaxX = 400.0;
      this.boundMinX = 30.0; this.boundMaxX = 560.0;
      this.homeX = 140.0; this.groundY = 0; this.returnT = 0;
      this.returnFromX = 140.0; this.returning = false; this.homeGlide = true;
      this.strikeU = 0; this.strikeArc = 0; this.strikeHit = false;
      this.comboIndex = 0; this.comboQueue = 0;
      this.stepL = this.stepR = this.plantedL = this.plantedR = false;
      this.hitFired = false; this.settledT = 0; this.hitJolt = 0; this.slashEmit = 0;
      this.arcPrevValid = false; this.arcPrevHand = { x: 0, y: 0 };
      this.tail = [{ x: 0, y: 0 }, { x: 0, y: 0 }, { x: 0, y: 0 }, { x: 0, y: 0 }];
      this.bones = [];
      for (let i = 0; i < BONE_COUNT; ++i) this.bones.push({ pos: { x: 0, y: 0 }, angle: 0 });
      this.reset({ x: 140, y: 0 });
    }
    reset(startPos) {
      this.pos = { x: startPos.x, y: startPos.y };
      this.vel = { x: 0, y: 0 }; this.face = 1.0; this.state = RIG.IDLE;
      this.stateT = 0; this.idleT = 0; this.gait = 0; this.bodyAngle = 0;
      this.knockVel = { x: 0, y: 0 }; this.knockSpin = 0;
      this.strikeU = 0; this.strikeArc = 0; this.strikeHit = false;
      this.comboIndex = 0; this.comboQueue = 0;
      this.dashU = 0; this.lungeVel = 0; this.knockTotal = this.knockU = 0;
      this.stepL = false; this.stepR = false; this.plantedL = this.plantedR = false;
      this.hitFired = false; this.settledT = 0; this.hitJolt = 0;
      this.slashEmit = 0; this.arcPrevValid = false;
      this.returning = false; this.returnT = 0; this.returnFromX = this.homeX;
      P().worldJoint(this, L().keyToPose(L().evalIdlePose(0)));
      for (let i = 0; i < 4; ++i) this.tail[i] = {
        x: this.pos.x - (9.0 + kTailSeg * i) * this.scale, y: this.pos.y + (2.0 + i) * this.scale };
      stepTail(this, { vec: { x: 0, y: 0 }, gust: 0 }, 0.0001, 0.0);
      P().fillBones(this);
    }
    setState(s) {
      const prev = this.state;
      this.state = s; this.stateT = 0; this.hitFired = false;
      this.strikeHit = false; this.lungeVel = 0;
      // После бега, удара, рывка или полёта — вернуться в домашнюю стойку.
      if (s === RIG.IDLE && (prev === RIG.RUN || prev === RIG.STRIKE ||
          prev === RIG.DASH || prev === RIG.KNOCKBACK)) {
        this.returnFromX = this.pos.x; this.returnT = 0; this.returning = true;
        this.pos.y = this.groundY; this.face = 1.0; this.idleT = 0;
      }
      if (s === RIG.STRIKE) {
        if (prev !== RIG.STRIKE) this.comboIndex = 0;
        this.strikeU = 0; this.strikeArc = 0;
        this.slashEmit = 0; this.arcPrevValid = false;
      }
      if (s === RIG.DASH) this.dashU = 0;
      if (s !== RIG.RUN) this.vel = { x: 0, y: 0 };
      if (s !== RIG.KNOCKBACK) {
        this.bodyAngle = 0; this.knockSpin = 0; this.settledT = 0;
        this.knockVel = { x: 0, y: 0 };
      }
    }
    // Домой за 0.28 с по easeOutCubic; обе стопы на groundY.
    stepHomeReturn(dt) {
      if (!this.returning || !this.homeGlide) return;
      this.returnT += dt;
      const t = M().clampd(this.returnT / kReturnDur, 0, 1);
      this.pos.x = M().lerpd(this.returnFromX, this.homeX, easeOutCubic(t));
      this.pos.y = this.groundY; if (t >= 1) { this.pos.x = this.homeX; this.returning = false; }
    }
    requestStrike() {
      if (this.state === RIG.STRIKE) { this.comboQueue = 0.30; return; }
      if (this.state === RIG.KNOCKBACK) return;
      this.comboIndex = 0;
      this.setState(RIG.STRIKE);
    }
    startDash() {
      if (this.state === RIG.KNOCKBACK) return;
      this.setState(RIG.DASH);
    }
    applyKnockback(dir, force) {
      const m = M();
      let d = m.norm(dir);
      if (m.len(d) < 0.5) d = { x: 0, y: -1 };
      this.state = RIG.KNOCKBACK; this.stateT = 0;
      this.hitFired = true; this.strikeHit = false;
      this.comboQueue = 0; this.lungeVel = 0; this.vel = { x: 0, y: 0 };
      this.knockVel = { x: d.x * force, y: d.y * force - force * 0.85 };
      const spin = m.clampd(force * 0.0045, 0.8, 6.5);
      this.knockSpin = d.x >= 0 ? spin : -spin;
      if (Math.abs(d.x) < 0.15) this.knockSpin = spin * this.face;
      this.pos.y = Math.min(this.pos.y, -1.0);
      this.settledT = 0; this.knockU = 0;
      const vy = Math.abs(this.knockVel.y);
      this.knockTotal = m.clampd(vy / kKnockGravity * 1.6 + 0.85, 1.1, 3.2);
    }
    update(dt, wind, time) {
      const m = M();
      dt = m.clampd(dt, 0.0001, 0.05);
      this.stateT += dt; this.idleT += dt;
      this.stepHomeReturn(dt);
      this.stepL = false; this.stepR = false; this.strikeHit = false;
      if (this.state !== RIG.STRIKE && this.state !== RIG.DASH) this.lungeVel = 0;
      let p = L().keyToPose(L().evalIdlePose(this.idleT));
      if (this.state === RIG.RUN) p = this.stepRun(dt);
      else if (this.state === RIG.STRIKE) p = this.stepStrike(dt);
      else if (this.state === RIG.DASH) p = this.stepDash(dt);
      else if (this.state === RIG.KNOCKBACK) p = this.stepKnock(dt, time);
      P().worldJoint(this, p);
      if (this.state === RIG.IDLE) {
        this.footL.y = this.groundY; this.footR.y = this.groundY;
        this.ankleL.y = this.groundY - P().kAnkleH * this.scale;
        this.ankleR.y = this.ankleL.y;
      }
      this.applyJolt(dt);
      P().rotateBody(this);
      stepTail(this, wind, dt, time);
      P().fillBones(this);
      P().detectSteps(this);
    }
    // Микро-отдача кисти и плеча за 40 мс: ноги при этом на земле.
    applyJolt(dt) {
      if (this.hitJolt <= 0) return;
      const m = M(), k = (this.hitJolt / kJoltDur) * this.scale;
      const off = { x: -this.face * 5.5 * k, y: 1.5 * k };
      this.shoulderR = m.add(this.shoulderR, off);
      this.elbowR = m.add(this.elbowR, m.mul(off, 0.85));
      this.handR = m.add(this.handR, m.mul(off, 0.85));
      this.hitJolt = Math.max(0, this.hitJolt - dt);
    }
    stepRun(dt) {
      this.pos.x += this.face * this.runSpeed * dt;
      if (this.pos.x > this.runMaxX) { this.pos.x = this.runMaxX; this.face = -1; }
      if (this.pos.x < this.runMinX) { this.pos.x = this.runMinX; this.face = 1; }
      this.gait += dt * (6.0 + this.runSpeed * 0.026);
      this.vel = { x: this.face * this.runSpeed, y: 0 };
      return L().keyToPose(L().evalRunPose(this.gait));
    }
    stepStrike(dt) {
      const m = M();
      this.strikeU = m.clampd(this.stateT / kStrikeDur, 0, 1);
      const k = L().evalComboPose(this.comboIndex, this.strikeU);
      this.strikeArc = k.weaponArc;
      // Выпад: взрывное окно 0.22..0.38 — передняя нога втыкается, задняя толкает.
      if (this.strikeU >= 0.22 && this.strikeU < 0.38) this.lungeVel +=
        (this.comboIndex === 2 ? 5200.0 : 2600.0) * dt;
      this.lungeVel *= Math.exp(-kLungeDrag * dt);
      this.pos.x += this.face * this.lungeVel * dt;
      this.pos.x = m.clampd(this.pos.x, this.boundMinX, this.boundMaxX);
      if (!this.hitFired && this.strikeU >= 0.38) {
        this.hitFired = true; this.strikeHit = true; this.hitJolt = kJoltDur;
      }
      if (this.strikeU >= 1.0) {
        if (this.comboQueue > 0 && this.comboIndex < 2) {
          this.comboQueue = 0; this.comboIndex += 1;
          this.stateT = 0; this.strikeU = 0; this.strikeArc = 0;
          this.hitFired = false; this.strikeHit = false;
          this.slashEmit = 0; this.arcPrevValid = false;
        } else { this.comboQueue = 0; this.comboIndex = 0; this.setState(RIG.IDLE); }
      }
      return L().keyToPose(k);
    }
    stepDash(dt) {
      const m = M();
      this.dashU = m.clampd(this.stateT / kDashDur, 0, 1);
      const v = kDashVel * (1.0 - this.dashU) * (1.0 - this.dashU);
      this.pos.x = m.clampd(this.pos.x + this.face * v * dt, this.boundMinX, this.boundMaxX);
      this.vel = { x: this.face * v, y: 0 };
      if (this.dashU >= 1.0) { this.setState(RIG.IDLE); this.face = 1.0; }
      return L().keyToPose(L().evalDashPose(this.dashU));
    }
    stepKnock(dt, time) {
      const m = M();
      this.knockU = this.knockTotal > 1e-6 ? m.clampd(this.stateT / this.knockTotal, 0, 1) : 1;
      this.knockVel.y += kKnockGravity * dt;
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
        this.bodyAngle = 0; this.knockSpin = 0; this.knockU = 1.0;
        this.knockVel = { x: 0, y: 0 }; this.setState(RIG.IDLE);
      }
      const k = L().evalKnockbackPose(this.knockU, ground);
      k.pelvisOffset = { x: k.pelvisOffset.x + Math.sin(time * 9.0) * 3.0, y: k.pelvisOffset.y };
      return L().keyToPose(k);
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
