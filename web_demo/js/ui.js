// ui.js — пульт песочницы: вкладки режимов, кнопки импульсов, ползунок масштаба,
// зацикливание кадров с фиксированным шагом 1/60 и плавной отрисовкой.
(function (root) {
  'use strict';
  const G = (root.Glade = root.Glade || {});

  const STEP = 1 / 60;

  function $(id) { return document.getElementById(id); }

  // Кнопки режимов: активная подсвечивается, остальные гаснут.
  function setModeActive(sc, mode) {
    for (const m of ['idle', 'run', 'strike']) {
      const b = $('btn-' + m);
      if (b) b.classList.toggle('on', m === mode);
    }
    document.querySelectorAll('[data-mode]').forEach((el) => {
      el.classList.toggle('on', el.dataset.mode === mode);
    });
    if (mode === 'idle') sc.setMode(0);
    if (mode === 'run') sc.setMode(1);
    if (mode === 'strike') sc.setMode(2);
  }

  // Подписи кнопок и ползунка — по-русски, коротко.
  function bindControls(sc) {
    const tabs = document.querySelectorAll('[data-mode]');
    tabs.forEach((el) => {
      el.addEventListener('click', () => setModeActive(sc, el.dataset.mode));
    });
    $('btn-knock').addEventListener('click', () => {
      sc.knockback();
      document.querySelectorAll('[data-mode]').forEach((el) => {
        el.classList.toggle('on', el.dataset.mode === 'idle');
      });
    });
    $('btn-gust').addEventListener('click', () => sc.gust());
    $('btn-hit').addEventListener('click', () => sc.hitMonster());
    const slider = $('scale');
    const scaleOut = $('scale-val');
    slider.addEventListener('input', () => {
      const k = parseFloat(slider.value);
      scaleOut.textContent = k.toFixed(2) + 'x';
      sc.setHeroScale(k);
    });
    scaleOut.textContent = parseFloat(slider.value).toFixed(2) + 'x';
  }

  function resize(canvas) {
    const dpr = Math.min(2, (root.devicePixelRatio || 1));
    const r = canvas.getBoundingClientRect();
    const w = Math.max(320, Math.floor(r.width * dpr));
    const h = Math.max(200, Math.floor(r.height * dpr));
    if (canvas.width !== w || canvas.height !== h) {
      canvas.width = w;
      canvas.height = h;
    }
  }

  function start() {
    const canvas = $('stage');
    const ctx = canvas.getContext('2d', { alpha: false });
    const sc = new (G.SandboxScene)();
    bindControls(sc);
    setModeActive(sc, 'idle');
    let acc = 0;
    let last = performance.now();
    function frame(now) {
      let dt = (now - last) / 1000;
      last = now;
      if (dt > 0.1) dt = 0.1;
      acc += dt;
      let guard = 0;
      while (acc >= STEP && guard++ < 6) {
        sc.step(STEP);
        acc -= STEP;
      }
      resize(canvas);
      G.Render.drawScene(ctx, sc, canvas.width, canvas.height);
      // Строка состояния: число живых атомов героя и шаг физики.
      const st = $('status');
      if (st) {
        st.textContent = 'атомов героя: ' + sc.atoms.countActive() +
          ' · шаг физики: ' + Math.round(1 / STEP) + ' Гц';
      }
      requestAnimationFrame(frame);
    }
    requestAnimationFrame(frame);
  }

  if (typeof document !== 'undefined' && document.readyState !== 'loading') {
    start();
  } else if (typeof document !== 'undefined') {
    document.addEventListener('DOMContentLoaded', start);
  }

  G.Ui = { start, STEP };
})(typeof self !== 'undefined' ? self : globalThis);
