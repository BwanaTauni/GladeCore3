// ui.js — пульт песочницы: вкладки режимов, кнопки импульсов, ползунок
// масштаба, пауза с шагом 1/60 с и переключатель раскадровки.
(function (root) {
  'use strict';
  const G = (root.Glade = root.Glade || {});
  const STEP = 1 / 60;
  function $(id) { return document.getElementById(id); }

  // Кнопки режимов: активная подсвечивается, остальные гаснут.
  function setModeActive(sc, mode) {
    document.querySelectorAll('[data-mode]').forEach((el) => {
      el.classList.toggle('on', el.dataset.mode === mode);
    });
    if (mode === 'idle') sc.setMode(0);
    if (mode === 'run') sc.setMode(1);
  }

  // Подписи кнопок и ползунка — по-русски, коротко.
  function bindControls(sc, state) {
    const tabs = document.querySelectorAll('[data-mode]');
    tabs.forEach((el) => {
      el.addEventListener('click', () => {
        // Повторное нажатие «Комбо» докидывает следующий удар в цепочку.
        if (el.dataset.mode === 'combo') sc.comboStrike();
        setModeActive(sc, el.dataset.mode);
      });
    });
    $('btn-dash').addEventListener('click', () => sc.dash());
    $('btn-knock').addEventListener('click', () => sc.knockback());
    $('btn-gust').addEventListener('click', () => sc.gust());
    const pause = $('btn-pause'), step = $('btn-step'), film = $('btn-film');
    pause.addEventListener('click', () => {
      state.paused = !state.paused;
      pause.textContent = state.paused ? 'Пуск' : 'Пауза';
      pause.classList.toggle('on', state.paused);
    });
    // Один клик «Шаг (+1)» = ровно один кадр симуляции (1/60 с) на паузе.
    step.addEventListener('click', () => {
      if (state.paused) state.steps += 1;
    });
    film.addEventListener('click', () => {
      state.filmstrip = !state.filmstrip;
      film.classList.toggle('on', state.filmstrip);
    });
    const slider = $('scale'), scaleOut = $('scale-val');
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
      canvas.width = w; canvas.height = h;
    }
  }

  function start() {
    const canvas = $('stage');
    const ctx = canvas.getContext('2d', { alpha: false });
    const sc = new (G.SandboxScene)();
    const state = { paused: false, filmstrip: false, steps: 0 };
    bindControls(sc, state);
    setModeActive(sc, 'idle');
    let acc = 0, last = performance.now();
    function frame(now) {
      let dt = (now - last) / 1000;
      last = now;
      if (dt > 0.1) dt = 0.1;
      if (state.paused) {
        while (state.steps > 0) { sc.step(STEP); --state.steps; }
        acc = 0;
      } else {
        acc += dt;
        let guard = 0;
        while (acc >= STEP && guard++ < 6) { sc.step(STEP); acc -= STEP; }
      }
      resize(canvas);
      G.Render.drawScene(ctx, sc, canvas.width, canvas.height);
      if (state.filmstrip)
        G.Render.drawFilmstrip(ctx, sc, canvas.width, canvas.height);
      // Строка состояния: атомы героя, шаг физики, пауза и ход комбо.
      const st = $('status');
      if (st) {
        const combo = sc.hero.state === 2 ?
          ' · комбо ' + (sc.hero.comboIndex + 1) + '/3' : '';
        const mode = (state.paused ? ' · пауза' : '') +
          (state.filmstrip ? ' · слайды' : '');
        st.textContent = 'атомов героя: ' + sc.atoms.countActive() +
          ' · шаг физики: ' + Math.round(1 / STEP) + ' Гц' + combo + mode;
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
