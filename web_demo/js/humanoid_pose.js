// humanoid_pose.js — позы духа-человека: покой, бег, удар, кувырок,
// мировые суставы из углов позы (зеркало humanoid_pose.cpp).
(function (root) {
  'use strict';
  const G = (root.Glade = root.Glade || {});
  const M = () => G.M;

  const kHipH = 100.0, kSpine = 46.0, kNeck = 15.0, kHeadUp = 13.0;
  const kShoulderHalf = 27.0, kShoulderDrop = 3.0, kHipHalf = 12.0;
  const kUpperArm = 30.0, kThigh = 46.0, kAnkleH = 8.0, kTailSeg = 15.0;
  const kStrikeDur = 0.56, kGrounded = 1.6;
  const RIG = { IDLE: 0, RUN: 1, STRIKE: 2, KNOCKBACK: 3 };
  const B = {
    PELVIS: 0, CHEST: 1, NECK: 2, HEAD: 3, UARM_L: 4, UARM_R: 5,
    FARM_L: 6, FARM_R: 7, THIGH_L: 8, THIGH_R: 9, SHIN_L: 10, SHIN_R: 11,
    TAIL0: 12, TAIL1: 13, TAIL2: 14, TAIL3: 15
  };
  const BONE_COUNT = 16;

  function smooth01(t) { t = M().clampd(t, 0, 1); return t * t * (3 - 2 * t); }
  function armPoint(ang, reach) {
    return { x: Math.cos(ang) * reach, y: Math.sin(ang) * reach };
  }
  function angOf(d) { return Math.atan2(d.y, d.x); }

  function kneeAt(hip, ankle, thigh) {
    const m = M();
    const d = m.sub(ankle, hip);
    const l = m.len(d);
    const n = l > 1e-6 ? m.mul(d, 1 / l) : { x: 0, y: 1 };
    const half = m.clampd(l * 0.5, 0, thigh * 0.98);
    const b = Math.sqrt(Math.max(0, thigh * thigh - half * half));
    const mid = m.mul(m.add(hip, ankle), 0.5);
    return { x: mid.x + n.y * b, y: mid.y - n.x * b };
  }

  function elbowAt(sh, hand, upper) {
    const m = M();
    const d = m.sub(hand, sh);
    const l = m.len(d);
    const n = l > 1e-6 ? m.mul(d, 1 / l) : { x: 0, y: 1 };
    const half = m.clampd(l * 0.5, 0, upper * 0.98);
    const b = Math.sqrt(Math.max(0, upper * upper - half * half));
    return { x: sh.x + d.x * 0.5 - n.y * b, y: sh.y + d.y * 0.5 + n.x * b };
  }

  function poseIdle(t) {
    const br = Math.sin(t * 1.9);
    const sw = Math.sin(t * 1.13);
    const hip = { x: 1.6 * sw, y: -(kHipH - 4.0) + 1.0 * br };
    const chest = { x: hip.x + 1.2 + 0.8 * sw, y: hip.y - kSpine + 0.8 * br };
    const neck = { x: chest.x + 0.8, y: chest.y - kNeck };
    const head = { x: neck.x + 1.0 + 0.6 * Math.sin(t * 1.13 + 1.0),
                   y: neck.y - kHeadUp - 0.6 * br };
    return {
      hip, chest, neck, head,
      footL: { x: -10.0 - 0.8 * sw, y: 0 },
      footR: { x: 9.0 + 0.6 * sw, y: 0 },
      handL: armPoint(1.32 + 0.08 * Math.sin(t * 1.6 + 0.5), 54.0),
      handR: armPoint(1.28 + 0.09 * Math.sin(t * 1.6 + 2.1), 54.0)
    };
  }

  function poseRun(g) {
    const s = Math.sin(g);
    const bob = 4.0 * Math.abs(s);
    const hip = { x: 0, y: -(kHipH - 9.0) - bob };
    const chest = { x: 13.0, y: hip.y - kSpine + 1.0 };
    const neck = { x: chest.x + 3.0, y: chest.y - kNeck + 1.0 };
    const head = { x: neck.x + 2.5, y: neck.y - kHeadUp };
    return {
      hip, chest, neck, head,
      footL: { x: Math.sin(g + Math.PI) * 44.0,
               y: -Math.max(0, Math.cos(g + Math.PI)) * 22.0 },
      footR: { x: Math.sin(g) * 44.0, y: -Math.max(0, Math.cos(g)) * 22.0 },
      handL: armPoint(1.45 - 0.55 * s, 48.0),
      handR: armPoint(1.45 + 0.55 * s, 48.0)
    };
  }

  // Удар: замах -> косой взмах -> откат; arc — доля дуги 0..1.
  function poseStrike(u) {
    const m = M();
    let ang = 1.30, leanx = 2.0, crouch = 0.0, reach = 54.0, arc = 0.0;
    if (u < 0.32) {
      const k = smooth01(u / 0.32);
      ang = m.lerpd(1.30, -2.05, k);
      leanx = m.lerpd(2.0, -4.0, k);
      crouch = 5.0 * k;
      reach = m.lerpd(54.0, 50.0, k);
    } else if (u < 0.55) {
      const k = smooth01((u - 0.32) / 0.23);
      ang = m.lerpd(-2.05, 0.62, k);
      leanx = m.lerpd(-4.0, 14.0, k);
      crouch = m.lerpd(5.0, -2.0, k);
      reach = m.lerpd(50.0, 64.0, k);
      arc = k;
    } else {
      const k = smooth01((u - 0.55) / 0.45);
      ang = m.lerpd(0.62, 1.30, k);
      leanx = m.lerpd(14.0, 2.0, k);
      crouch = m.lerpd(-2.0, 0.0, k);
      reach = m.lerpd(64.0, 54.0, k);
    }
    const hip = { x: -0.25 * leanx, y: -(kHipH - 4.0) + 0.6 * crouch };
    const chest = { x: hip.x + leanx, y: hip.y - kSpine };
    const neck = { x: chest.x + 0.5 + 0.15 * leanx, y: chest.y - kNeck };
    const head = { x: neck.x + 0.8 + 0.25 * leanx, y: neck.y - kHeadUp };
    const step = Math.max(0, leanx);
    return {
      hip, chest, neck, head, arc,
      footR: { x: 12.0 + 0.5 * step, y: 0 },
      footL: { x: -11.0 - 0.2 * step, y: 0 },
      handL: armPoint(0.95 - 0.4 * (step / 14.0), 44.0),
      handR: armPoint(ang, reach)
    };
  }

  function poseTumble(t) {
    const hip = { x: 0, y: -(kHipH - 4.0) };
    const chest = { x: -6.0, y: hip.y - kSpine };
    const neck = { x: chest.x - 2.0, y: chest.y - kNeck };
    const head = { x: neck.x - 2.0, y: neck.y - kHeadUp };
    return {
      hip, chest, neck, head,
      handL: armPoint(2.6 + 0.22 * Math.sin(t * 9.0), 52.0),
      handR: armPoint(-0.4 + 0.25 * Math.sin(t * 8.0 + 1.0), 50.0),
      footL: { x: -24.0 + 5.0 * Math.sin(t * 7.0),
               y: -26.0 + 6.0 * Math.sin(t * 7.0 + 1.0) },
      footR: { x: 14.0 + 5.0 * Math.sin(t * 8.0 + 2.0),
               y: -14.0 + 5.0 * Math.sin(t * 8.0) }
    };
  }

  // Мировые суставы из позы: зеркало лица, масштаб, опора pos.
  function worldJoint(r, p) {
    const m = M();
    const s = r.scale, f = r.face;
    const W = (v) => ({ x: r.pos.x + f * v.x * s, y: r.pos.y + v.y * s });
    r.pelvis = W(p.hip);
    r.chest = W(p.chest);
    r.neck = W(p.neck);
    r.head = W(p.head);
    r.headTip = { x: r.head.x, y: r.head.y - 22.0 * s };
    const torso = m.norm(m.sub(r.pelvis, r.chest));
    const perp = { x: torso.y, y: -torso.x };
    r.shoulderR = m.add(m.add(r.chest, m.mul(perp, kShoulderHalf * s)),
                        m.mul(torso, kShoulderDrop * s));
    r.shoulderL = m.add(m.sub(r.chest, m.mul(perp, kShoulderHalf * s)),
                        m.mul(torso, kShoulderDrop * s));
    r.handR = { x: r.shoulderR.x + f * p.handR.x * s,
                y: r.shoulderR.y + p.handR.y * s };
    r.handL = { x: r.shoulderL.x + f * p.handL.x * s,
                y: r.shoulderL.y + p.handL.y * s };
    r.elbowR = elbowAt(r.shoulderR, r.handR, kUpperArm * s);
    r.elbowL = elbowAt(r.shoulderL, r.handL, kUpperArm * s);
    r.hipR = m.add(r.pelvis, m.mul(perp, kHipHalf * s));
    r.hipL = m.sub(r.pelvis, m.mul(perp, kHipHalf * s));
    r.footR = W(p.footR);
    r.footL = W(p.footL);
    r.ankleR = { x: r.footR.x, y: r.footR.y - kAnkleH * s };
    r.ankleL = { x: r.footL.x, y: r.footL.y - kAnkleH * s };
    r.kneeR = kneeAt(r.hipR, r.ankleR, kThigh * s);
    r.kneeL = kneeAt(r.hipL, r.ankleL, kThigh * s);
  }

  function rotateBody(r) {
    if (Math.abs(r.bodyAngle) < 1e-9) return;
    const piv = r.pelvis;
    const keys = ['chest', 'neck', 'head', 'headTip', 'shoulderL', 'shoulderR',
      'elbowL', 'elbowR', 'handL', 'handR', 'hipL', 'hipR', 'kneeL', 'kneeR',
      'ankleL', 'ankleR', 'footL', 'footR'];
    for (const k of keys) r[k] = M().add(piv, M().rotate(M().sub(r[k], piv), r.bodyAngle));
    for (let i = 1; i < r.tail.length; ++i)
      r.tail[i] = M().add(piv, M().rotate(M().sub(r.tail[i], piv), r.bodyAngle));
  }

  function fillBones(r) {
    const m = M();
    const b = r.bones;
    const d = m.norm(m.sub(r.pelvis, r.chest));
    const ta = Math.atan2(-d.x, d.y);
    b[B.PELVIS] = { pos: r.pelvis, angle: ta };
    b[B.CHEST] = { pos: r.chest, angle: ta };
    b[B.NECK] = { pos: r.neck, angle: ta };
    b[B.HEAD] = { pos: r.head, angle: ta * 0.5 };
    b[B.UARM_L] = { pos: r.shoulderL, angle: angOf(m.sub(r.elbowL, r.shoulderL)) };
    b[B.UARM_R] = { pos: r.shoulderR, angle: angOf(m.sub(r.elbowR, r.shoulderR)) };
    b[B.FARM_L] = { pos: r.elbowL, angle: angOf(m.sub(r.handL, r.elbowL)) };
    b[B.FARM_R] = { pos: r.elbowR, angle: angOf(m.sub(r.handR, r.elbowR)) };
    b[B.THIGH_L] = { pos: r.hipL, angle: angOf(m.sub(r.kneeL, r.hipL)) };
    b[B.THIGH_R] = { pos: r.hipR, angle: angOf(m.sub(r.kneeR, r.hipR)) };
    b[B.SHIN_L] = { pos: r.kneeL, angle: angOf(m.sub(r.ankleL, r.kneeL)) };
    b[B.SHIN_R] = { pos: r.kneeR, angle: angOf(m.sub(r.ankleR, r.kneeR)) };
    for (let i = 0; i < 4; ++i) {
      const a = r.tail[i];
      const nxt = i + 1 < 4 ? r.tail[i + 1]
        : m.add(r.tail[i], m.sub(r.tail[i], r.tail[i - 1]));
      b[B.TAIL0 + i] = { pos: a, angle: angOf(m.sub(nxt, a)) };
    }
  }

  function detectSteps(r) {
    if (r.state === RIG.KNOCKBACK) return;
    const gy = r.pos.y - kGrounded * r.scale;
    const pl = r.footL.y >= gy;
    const pr = r.footR.y >= gy;
    if (pl && !r.plantedL) r.stepL = true;
    if (pr && !r.plantedR) r.stepR = true;
    r.plantedL = pl;
    r.plantedR = pr;
  }

  G.Pose = { kHipH, kSpine, kNeck, kHeadUp, kShoulderHalf, kTailSeg,
    kStrikeDur, kThigh, kAnkleH, kUpperArm, kHipHalf, kShoulderDrop };
  G.Pose.kneeAt = kneeAt;
  G.Pose.elbowAt = elbowAt;
  G.Pose.poseIdle = poseIdle;
  G.Pose.poseRun = poseRun;
  G.Pose.poseStrike = poseStrike;
  G.Pose.poseTumble = poseTumble;
  G.Pose.worldJoint = worldJoint;
  G.Pose.fillBones = fillBones;
  G.Pose.rotateBody = rotateBody;
  G.Pose.detectSteps = detectSteps;
})(typeof self !== 'undefined' ? self : globalThis);
