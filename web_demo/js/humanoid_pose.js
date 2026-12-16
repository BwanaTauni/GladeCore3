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
    return { x: mid.x - n.y * b, y: mid.y + n.x * b };
  }

  // Критически демпфированная пружина (zeta=1.05): таз без качки прижат
  // к опорной стопе на groundY = 0 (зеркало humanoid_pose.cpp).
  function settleToGround(r) {
    if (r.state === RIG.KNOCKBACK) return;
    const planted = Math.max(r.footL.y, r.footR.y);
    const dy = -planted * G.PoseLib.critSpring(0.55, 1.05);
    if (Math.abs(dy) < 1e-9) return;
    const keys = ['pelvis', 'chest', 'neck', 'head', 'headTip', 'shoulderL',
      'shoulderR', 'elbowL', 'elbowR', 'handL', 'handR', 'hipL', 'hipR',
      'kneeL', 'kneeR', 'ankleL', 'ankleR', 'footL', 'footR'];
    for (const k of keys) r[k].y += dy;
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

  // Стойка, бег и удар — тонкие обёртки над PoseLib: один источник истины
  // по стойке (широкая база, наклон только вперёд; зеркало C++).
  function poseIdle(t) { return G.PoseLib.keyToPose(G.PoseLib.evalIdlePose(t)); }

  function poseRun(g) { return G.PoseLib.keyToPose(G.PoseLib.evalRunPose(g)); }

  function poseStrike(u) {
    const k = G.PoseLib.evalComboPose(0, u);
    const p = G.PoseLib.keyToPose(k);
    p.arc = k.weaponArc;
    return p;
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
    settleToGround(r);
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
