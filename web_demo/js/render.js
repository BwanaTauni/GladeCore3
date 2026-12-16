// render.js — отрисовка песочницы на Canvas 2D: земля, трава, дерево, монстр,
// герой; пиксели 1..5, ленты скорости, затухание прозрачности, свечение жара.
(function (root) {
  'use strict';
  const G = (root.Glade = root.Glade || {});
  const C = () => G.Mat.COLORS;

  const VIEW_W_WIDE = 760;    // ширина мира в единицах на широком экране
  const VIEW_W_TALL = 640;    // на вертикальном экране — вся поляна без обрезки
  const VIEW_CX = 340;        // центр компактной сцены (герой 140, монстр 470)
  const GROUND_SCREEN_Y = 0.76;  // доля высоты кадра, где стоит земля
  const SHAKE_PX = 9.0;       // размах тряски камеры при ударе, px

  function rgba(c, a) {
    return 'rgba(' + (c[0] | 0) + ',' + (c[1] | 0) + ',' + (c[2] | 0) + ',' +
      (a < 0 ? 0 : (a > 1 ? 1 : a)).toFixed(3) + ')';
  }

  // 18-цветный фон неба: тёмный градиент сверху к сумеречному низу.
  function drawSky(ctx, W, H) {
    const g = ctx.createLinearGradient(0, 0, 0, H);
    g.addColorStop(0, '#0b1016');
    g.addColorStop(0.55, '#101a22');
    g.addColorStop(1, '#14222a');
    ctx.fillStyle = g;
    ctx.fillRect(0, 0, W, H);
  }

  function drawGround(ctx, W, H, gy) {
    const g = ctx.createLinearGradient(0, gy - 40, 0, H);
    g.addColorStop(0, '#1b2b33');
    g.addColorStop(1, '#0e181d');
    ctx.fillStyle = g;
    ctx.fillRect(0, gy - 30, W, H - gy + 30);
    ctx.fillStyle = 'rgba(120,200,140,0.10)';
    ctx.fillRect(0, gy - 2, W, 3);
  }

  // Трава: ломаная из трёх сегментов, цвет по роли, кончик светлее.
  function drawGrass(ctx, sc, tx, ty, k) {
    for (let i = 0; i < sc.grass.count; ++i) {
      const b = sc.grass.blades[i];
      const p0 = sc.grass.pointOf(i, 0);
      const p1 = sc.grass.pointOf(i, 1);
      const p2 = sc.grass.pointOf(i, 2);
      const p3 = sc.grass.tipOf(i);
      const col = C()[4];
      const shade = 0.55 + 0.35 * (1 - b.crush);
      ctx.strokeStyle = rgba([col[0] * shade, col[1] * shade, col[2] * shade], 0.9);
      ctx.lineWidth = Math.max(1, 1.6 * k);
      ctx.lineCap = 'round';
      ctx.beginPath();
      ctx.moveTo(tx(p0.x), ty(p0.y));
      ctx.lineTo(tx(p1.x), ty(p1.y)); ctx.lineTo(tx(p2.x), ty(p2.y));
      ctx.lineTo(tx(p3.x), ty(p3.y));
      ctx.stroke();
    }
  }

  // Ствол дерева: ломаная по узлам, сужающаяся кверху.
  function drawTrunk(ctx, sc, tx, ty, k) {
    const t = sc.tree;
    const col = C()[5];
    for (let i = 1; i < t.node.length; ++i) {
      const a = t.node[i - 1], b = t.node[i];
      const w = (16.0 - 2.0 * i) * t.scale * k;
      ctx.strokeStyle = rgba(col, 0.95);
      ctx.lineWidth = Math.max(2, w);
      ctx.lineCap = 'round';
      ctx.beginPath();
      ctx.moveTo(tx(a.x), ty(a.y));
      ctx.lineTo(tx(b.x), ty(b.y));
      ctx.stroke();
    }
    // Ветви: три коротких отвода от верхних узлов.
    const top = t.node[t.node.length - 1];
    ctx.lineWidth = Math.max(2, 4.5 * t.scale * k);
    for (const s of [-1, 1]) {
      ctx.beginPath(); ctx.moveTo(tx(top.x), ty(top.y + 14));
      ctx.lineTo(tx(top.x + s * 34 * t.scale), ty(top.y + 4)); ctx.stroke();
    }
  }

  // Атомы с лентой скорости и добавкой свечения при жаре.
  function drawAtomList(ctx, list, tx, ty, k, opts) {
    const o = opts || {};
    for (const a of list) {
      if (o.onlyActive && !a.active) continue;
      if (a.alpha < 0.02) continue;
      const col = C()[a.mat.roleTag] || [200, 200, 200];
      const px = tx(a.pos.x), py = ty(a.pos.y);
      const size = Math.max(1, a.size * k);
      // Лента скорости: короткий хвост против движения.
      const sp = Math.sqrt(a.vel.x * a.vel.x + a.vel.y * a.vel.y);
      if (sp > 45.0) {
        const len = Math.min(18.0, sp * 0.05) * k;
        const dx = a.vel.x / sp, dy = a.vel.y / sp;
        const g = ctx.createLinearGradient(px, py, px - dx * len, py - dy * len);
        g.addColorStop(0, rgba(col, 0.5 * a.alpha));
        g.addColorStop(1, rgba(col, 0));
        ctx.strokeStyle = g; ctx.lineWidth = Math.max(1, size * 0.55);
        ctx.beginPath(); ctx.moveTo(px, py);
        ctx.lineTo(px - dx * len, py - dy * len); ctx.stroke();
      }
      // Свечение: аддитивный ореол при жаре выше 0.45.
      if (a.heat > 0.45) {
        const t = (a.heat - 0.45) / 0.55;
        const rc = a.mat.roleTag === 3 ? [120, 224, 255]
          : (a.mat.roleTag === 7 || a.mat.roleTag === 8 ? [255, 110, 60]
            : [255, 200, 110]);
        ctx.globalCompositeOperation = 'lighter';
        const gr = ctx.createRadialGradient(px, py, 0, px, py, size * 3.2);
        gr.addColorStop(0, rgba(rc, 0.42 * t * a.alpha));
        gr.addColorStop(1, rgba(rc, 0));
        ctx.fillStyle = gr;
        ctx.fillRect(px - size * 3.2, py - size * 3.2, size * 6.4, size * 6.4);
        ctx.globalCompositeOperation = 'source-over';
      }
      ctx.fillStyle = rgba(col, a.alpha);
      ctx.fillRect(px - size * 0.5, py - size * 0.5, size, size);
    }
  }

  function drawTree(ctx, sc, tx, ty, k) {
    drawTrunk(ctx, sc, tx, ty, k);
    const t = sc.tree;
    const leafCol = C()[6];
    for (const a of t.leaves) {
      const px = tx(a.pos.x), py = ty(a.pos.y);
      const size = Math.max(1, a.size * k);
      const fl = t.hitFlash;
      const r = leafCol[0] * (0.65 + 0.4 * fl), g = leafCol[1] * (0.75 + 0.3 * fl);
      ctx.fillStyle = rgba([r, g, leafCol[2] * (0.7 + 0.5 * fl)], a.alpha);
      ctx.fillRect(px - size * 0.5, py - size * 0.5, size, size);
    }
    for (const s of t.shed) {
      if (!s.active) continue;
      const px = tx(s.pos.x), py = ty(s.pos.y);
      const size = Math.max(1, s.size * k);
      ctx.fillStyle = rgba([150, 188, 92], s.alpha);
      ctx.fillRect(px - size * 0.5, py - size * 0.5, size, size);
    }
  }

  function drawMonster(ctx, sc, tx, ty, k) {
    drawAtomList(ctx, sc.monster.mesh.atoms, tx, ty, k, {});
    drawAtomList(ctx, sc.monster.mesh.aura, tx, ty, k, {});
  }

  // Серп взмаха: сужающаяся полупрозрачная дуга за клинком в окне 0.22..0.42.
  // Читается с 0.4x на телефоне: середина шире 7px, яркий холодный тон.
  function drawSlashArc(ctx, sc, tx, ty, k) {
    const h = sc.hero, u = h.strikeU;
    if (h.state !== 2 || u < 0.22 || u > 0.42) return;
    const prog = Math.min(1, (u - 0.22) / 0.16);
    const fade = u <= 0.38 ? 1 : 1 - (u - 0.38) / 0.04;
    const cx = tx(h.shoulderR.x), cy = ty(h.shoulderR.y);
    const r = Math.max(16, Math.hypot(tx(h.handR.x) - cx, ty(h.handR.y) - cy) * 1.08);
    const a0 = -2.15 * h.face, a1 = 0.85 * h.face;  // замах -> низ
    const lead = a0 + (a1 - a0) * prog, col = C()[3];
    ctx.save();
    ctx.globalCompositeOperation = 'lighter';
    ctx.lineCap = 'round';
    for (let i = 0; i < 14; ++i) {
      const t0 = i / 14, t1 = (i + 1) / 14;
      const th0 = lead + (a0 - lead) * t0, th1 = lead + (a0 - lead) * t1;
      const wid = (2.6 + 10.0 * t0) * k * (0.6 + 0.4 * prog) * fade;
      const al = (0.12 + 0.68 * t0 * t0) * fade;
      ctx.strokeStyle = rgba([col[0] + 60 * t0, col[1], col[2]], al);
      ctx.lineWidth = Math.max(1.4, wid);
      ctx.beginPath();
      ctx.arc(cx, cy, r, Math.min(th0, th1), Math.max(th0, th1)); ctx.stroke();
    }
    ctx.restore();
  }

  // Герой: тень, серп взмаха, атомы духа, вспышка отбрасывания.
  function drawHero(ctx, sc, tx, ty, k) {
    const h = sc.hero;
    const gy = ty(0);
    const rx = 44 * h.scale * k;
    ctx.fillStyle = 'rgba(0,0,0,0.32)';
    ctx.beginPath();
    ctx.ellipse(tx(h.pos.x), gy + 2, rx, rx * 0.34, 0, 0, Math.PI * 2);
    ctx.fill();
    if (h.state === 3) {
      ctx.fillStyle = 'rgba(255,220,140,0.10)';
      ctx.beginPath();
      const TAU = Math.PI * 2;
      ctx.ellipse(tx(h.pelvis.x), ty(h.pelvis.y), rx * 1.1, rx * 0.7, 0, 0, TAU);
      ctx.fill();
    }
    drawSlashArc(ctx, sc, tx, ty, k);
    drawAtomList(ctx, sc.atoms.atoms, tx, ty, k, { onlyActive: true });
  }

  // Вспышка удара: кольцо и тёплое пятно в точке попадания во время hitstop.
  function drawImpact(ctx, sc, tx, ty, k) {
    if (sc.hitstopTimer <= 0) return;
    const p = sc.impactPoint;
    const r = Math.max(12, sc.impactRadius * 0.55) * k;
    const a = Math.min(1, sc.hitstopTimer / 0.055);
    ctx.globalCompositeOperation = 'lighter';
    const g = ctx.createRadialGradient(tx(p.x), ty(p.y), 0, tx(p.x), ty(p.y), r);
    g.addColorStop(0, 'rgba(255,236,180,' + (0.75 * a).toFixed(3) + ')');
    g.addColorStop(1, 'rgba(255,150,70,0)');
    ctx.fillStyle = g;
    ctx.fillRect(tx(p.x) - r, ty(p.y) - r, r * 2, r * 2);
    ctx.globalCompositeOperation = 'source-over';
    ctx.strokeStyle = 'rgba(255,240,200,' + (0.8 * a).toFixed(3) + ')';
    ctx.lineWidth = Math.max(1.5, 3.0 * k);
    ctx.beginPath();
    ctx.ellipse(tx(p.x), ty(p.y), r * 0.82, r * 0.62, 0, 0, Math.PI * 2); ctx.stroke();
  }

  // Мягкое слежение камеры и микро-тряска от удара.
  function cameraOf(sc) {
    const follow = (sc.camX - 270.0) * 0.35;
    const sh = sc.cameraShake;
    const t = sc.time * 47.0;
    const ox = Math.sin(t * 1.7) * SHAKE_PX * sh;
    const oy = Math.cos(t * 2.3) * SHAKE_PX * 0.6 * sh;
    return { cx: VIEW_CX + follow + ox, cy: oy };
  }

  // Полный кадр: небо, земля, трава, дерево, монстр, герой, вспышка, подписи.
  // Камера мягко едет за героем и вздрагивает; вся поляна видна в портрете.
  function drawScene(ctx, sc, W, H) {
    const ppu = W / (W >= H * 1.15 ? VIEW_W_WIDE : VIEW_W_TALL);
    const gy = H * GROUND_SCREEN_Y;
    const cam = cameraOf(sc);
    const tx = (x) => W * 0.5 + (x - cam.cx) * ppu;
    const ty = (y) => gy + y * ppu + cam.cy;
    drawSky(ctx, W, H); drawGround(ctx, W, H, gy + cam.cy);
    drawGrass(ctx, sc, tx, ty, ppu); drawTree(ctx, sc, tx, ty, ppu);
    drawMonster(ctx, sc, tx, ty, ppu); drawHero(ctx, sc, tx, ty, ppu);
    drawImpact(ctx, sc, tx, ty, ppu); drawLabels(ctx, W, H, tx, ty);
  }

  function drawLabels(ctx, W, H, tx, ty) {
    ctx.font = '600 12px system-ui, -apple-system, Segoe UI, Roboto, sans-serif';
    ctx.fillStyle = 'rgba(190,220,235,0.55)'; ctx.textAlign = 'center';
    const ly = Math.min(H - 14, ty(26));
    ctx.fillText('дух · герой', tx(140), ly);
    ctx.fillText('атомное дерево', tx(330), ly);
    ctx.fillText('монстр', tx(470), ly);
  }

  G.Render = { drawScene, grassbladeColor: C };
})(typeof self !== 'undefined' ? self : globalThis);
