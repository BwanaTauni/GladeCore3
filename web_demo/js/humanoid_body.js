// humanoid_body.js — сборка атомов духа по костям (зеркало humanoid_body.cpp):
// торс каплей, плечи, голова с пламенем, руки, ноги, хвост тумана.
(function (root) {
  'use strict';
  const G = (root.Glade = root.Glade || {});
  const M = () => G.M;

  function ellipsoid(rng, rx, ry) {
    const a = rng.f01() * M().TAU;
    const r = Math.sqrt(rng.f01());
    return { x: Math.cos(a) * r * rx, y: Math.sin(a) * r * ry };
  }
  function localOf(b, world) {
    return M().rotate(M().sub(world, b.pos), -b.angle);
  }
  function alongBone(w, r, a, b, boneId, n, mat, width, rng) {
    const m = M();
    const bone = r.bones[boneId];
    for (let i = 0; i < n; ++i) {
      const t = (i + rng.f01()) / n;
      const p = m.lerp(a, b, t);
      const d = m.norm(m.sub(b, a));
      const nrm = { x: -d.y, y: d.x };
      const jit = rng.range(-width, width);
      const wp = { x: p.x + nrm.x * jit, y: p.y + nrm.y * jit };
      w.spawn(boneId, localOf(bone, wp), mat);
    }
  }

  function buildTorso(w, r, rng, P, B) {
    const core = P.spiritCore;
    const chest = r.bones[B.CHEST];
    for (let i = 0; i < 72; ++i) {
      const y = (4.0 + rng.f01() * (G.Pose.kSpine - 4.0)) * r.scale;
      const t = M().clampd(y / (G.Pose.kSpine * r.scale), 0, 1);
      const half = M().lerpd(25.0, 12.0, t) * r.scale;
      const u = rng.range(-1, 1);
      const x = u * half * (1 - 0.25 * u * u);
      w.spawn(B.CHEST, M().rotate({ x: x, y: y }, -chest.angle), core);
    }
    for (let i = 0; i < 10; ++i) {
      const off = ellipsoid(rng, 12.0 * r.scale, 8.0 * r.scale);
      w.spawn(B.PELVIS, off, core);
    }
  }

  function buildUpper(w, r, rng, P, B) {
    const m = M();
    const core = P.spiritCore;
    const chest = r.bones[B.CHEST];
    for (const side of [-1, 1]) {
      const sh = side > 0 ? r.shoulderR : r.shoulderL;
      for (let i = 0; i < 12; ++i) {
        const off = ellipsoid(rng, 10.0 * r.scale, 8.0 * r.scale);
        w.spawn(B.CHEST, localOf(chest, m.add(sh, off)), core);
      }
    }
    const b = { x: r.neck.x, y: r.neck.y - 6.0 * r.scale };
    alongBone(w, r, r.chest, b, B.NECK, 12, core, 6.0 * r.scale, rng);
  }

  function buildHead(w, r, rng, P, B) {
    const core = P.headCore;
    const head = r.bones[B.HEAD];
    for (let i = 0; i < 44; ++i) {
      const t = rng.f01();
      const u = rng.range(-1, 1);
      const y = (10.0 - t * 28.0) * r.scale;
      const half = (8.0 - 3.0 * t) * r.scale;
      const x = u * half * (1 - 0.2 * u * u);
      w.spawn(B.HEAD, localOf(head, { x: r.head.x + x, y: r.head.y + y }), core);
    }
    const flame = P.headFlame;
    for (let i = 0; i < 28; ++i) {
      const t = rng.f01();
      const y = (-14.0 - 22.0 * t) * r.scale;
      const half = (6.0 - 4.0 * t) * r.scale;
      const x = rng.range(-half, half) + Math.sin(t * 5.0) * 1.6 * r.scale;
      w.spawn(B.HEAD, localOf(head, { x: r.head.x + x, y: r.head.y + y }), flame);
    }
  }

  function buildArms(w, r, rng, P, B) {
    const m = M();
    const core = P.spiritCore, trail = P.energyTrail;
    for (let side = 0; side < 2; ++side) {
      const right = side === 1;
      const bu = right ? B.UARM_R : B.UARM_L;
      const bf = right ? B.FARM_R : B.FARM_L;
      const sh = right ? r.shoulderR : r.shoulderL;
      const el = right ? r.elbowR : r.elbowL;
      const ha = right ? r.handR : r.handL;
      alongBone(w, r, sh, el, bu, 20, core, 5.5 * r.scale, rng);
      alongBone(w, r, el, ha, bf, 20, core, 4.6 * r.scale, rng);
      const fore = r.bones[bf];
      for (let i = 0; i < 8; ++i) {
        const off = ellipsoid(rng, 5.5 * r.scale, 6.0 * r.scale);
        w.spawn(bf, localOf(fore, m.add(ha, off)), core);
      }
      for (let i = 0; i < 8; ++i) {
        const off = ellipsoid(rng, 6.0 * r.scale, 6.0 * r.scale);
        w.spawn(bf, localOf(fore, m.add(ha, off)), trail);
      }
    }
  }

  function buildLegs(w, r, rng, P, B) {
    const m = M();
    const core = P.spiritCore;
    for (let side = 0; side < 2; ++side) {
      const right = side === 1;
      const bt = right ? B.THIGH_R : B.THIGH_L;
      const bs = right ? B.SHIN_R : B.SHIN_L;
      const hip = right ? r.hipR : r.hipL;
      const kn = right ? r.kneeR : r.kneeL;
      const an = right ? r.ankleR : r.ankleL;
      const ft = right ? r.footR : r.footL;
      alongBone(w, r, hip, kn, bt, 24, core, 7.0 * r.scale, rng);
      alongBone(w, r, kn, an, bs, 22, core, 5.0 * r.scale, rng);
      const shin = r.bones[bs];
      for (let i = 0; i < 8; ++i) {
        const off = ellipsoid(rng, 9.5 * r.scale, 3.6 * r.scale);
        const p = { x: ft.x + off.x + r.face * 3.0, y: ft.y + off.y };
        w.spawn(bs, localOf(shin, p), core);
      }
    }
  }

  function buildTail(w, r, rng, P, B) {
    const m = M();
    const mist = P.mistWisp;
    for (let i = 0; i < 4; ++i) {
      const bid = B.TAIL0 + i;
      const b = r.bones[bid];
      const a = r.tail[i];
      const e = i + 1 < 4 ? r.tail[i + 1]
        : { x: a.x + (a.x - r.tail[i - 1].x), y: a.y + (a.y - r.tail[i - 1].y) };
      for (let k = 0; k < 16; ++k) {
        const t = rng.f01();
        const p = m.lerp(a, e, t);
        const off = ellipsoid(rng, 4.5 * r.scale, 6.5 * r.scale);
        w.spawn(bid, localOf(b, { x: p.x + off.x, y: p.y + off.y }), mist);
      }
    }
  }

  function buildHumanoidAtoms(world, rig, rng) {
    const P = G.Mat.presets;
    const B = G.Rig.B;
    buildTorso(world, rig, rng, P, B);
    buildUpper(world, rig, rng, P, B);
    buildHead(world, rig, rng, P, B);
    buildArms(world, rig, rng, P, B);
    buildLegs(world, rig, rng, P, B);
    buildTail(world, rig, rng, P, B);
  }


  // Гребень взмаха: плотная лента из 24 искр-энергии вдоль пути кисти.
  G.Rig.HumanoidRig.prototype.emitSlashArc = function (world) {
    const m = M();
    if (this.state !== G.Rig.RIG.STRIKE) return;
    if (this.strikeU < 0.22 || this.strikeU > 0.38) return;
    if (!this.arcPrevValid) {
      this.arcPrevHand = { x: this.handR.x, y: this.handR.y };
      this.arcPrevValid = true;
    }
    const a = this.arcPrevHand, b = this.handR, seg = m.sub(b, a);
    const sweep = m.len(seg);
    const tangent = sweep > 1e-4 ? m.mul(seg, 1 / sweep)
      : { x: this.face * 0.8, y: 0.6 };
    const side = { x: -tangent.y, y: tangent.x };
    const want = 24 - this.slashEmit, count = Math.floor(want < 5 ? want : 5);
    const mat = Object.assign({}, G.Mat.presets.energyTrail, {
      minSize: 1.9, maxSize: 4.6, minLife: 0.16, maxLife: 0.40,
      minAlpha: 0.55, maxAlpha: 1.0, stiffness: 2.0, damping: 1.4,
      turbulence: 0.4
    });
    const rng = world.rng, B = G.Rig.B;
    const hd = m.norm(m.sub(this.handR, this.elbowR));
    const hp = { x: -hd.y, y: hd.x };
    for (let i = 0; i < count; ++i) {
      const t = (i + 0.5) / 5.0;
      const jit = rng.range(-6.0, 6.0) * this.scale;
      const p = m.add(m.add(a, m.mul(seg, t)), m.mul(hp, jit));
      const v1 = rng.range(140.0, 260.0) * this.scale;
      const v2 = rng.range(-40.0, 40.0) * this.scale;
      const vel = { x: tangent.x * v1 + side.x * v2,
        y: tangent.y * v1 + side.y * v2 };
      const ax = rng.range(-30.0, 30.0);
      const at = world.spawn(B.FARM_R, { x: ax, y: 0 }, mat);
      at.oneShot = true; at.pos = p; at.vel = vel; at.heat = 1.0;
      at.stun = 0.0; at.alpha = 1.0; at.size = at.baseSize;
      at.age = at.maxLife * 0.05;
    }
    this.slashEmit += count;
    this.arcPrevHand = { x: this.handR.x, y: this.handR.y };
  };

  G.Body = { buildHumanoidAtoms, ellipsoid, localOf, alongBone };
})(typeof self !== 'undefined' ? self : globalThis);
