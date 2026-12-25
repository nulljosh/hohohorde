// Runs hohohorde.wasm on a canvas: picture, keys, fingers, game pads, sound and the saved best night.
export async function play(canvas, { seed, bot = false } = {}) {
  const res = await fetch('hohohorde.wasm?v=' + (window.HH_BUILD || ''));
  const { instance } = await WebAssembly.instantiate(await res.arrayBuffer());
  const g = instance.exports, ctx = canvas.getContext('2d', { alpha: false });
  const mem = () => g.memory.buffer;
  g.hh_boot(seed ?? (Date.now() & 0x7fffffff));
  try {
    const kept = JSON.parse(localStorage.getItem('hohohorde') || '[]');
    if (kept.length) { new Uint8Array(mem(), g.web_kept(), 64).set(kept); g.hh_load(g.web_kept(), kept.length); }
  } catch {}
  if (bot) g.hh_bot(1);

  let w = 480, h = 270, image;
  function size() {
    const r = canvas.getBoundingClientRect(), dpr = window.devicePixelRatio || 1, pw = r.width * dpr, ph = r.height * dpr;
    if (!pw || !ph) return;
    // Whole pixels only. About 270 tall on a wide screen, about 210 wide on a phone.
    const s = Math.max(1, Math.round(pw > ph ? ph / 270 : pw / 210), Math.ceil(pw / 640), Math.ceil(ph / 480));
    w = Math.floor(pw / s); h = Math.floor(ph / s);
    canvas.width = w; canvas.height = h; g.hh_size(w, h); image = null;
  }
  new ResizeObserver(size).observe(canvas); size();

  const KEY = { ArrowUp: 1, KeyW: 1, ArrowDown: 2, KeyS: 2, ArrowLeft: 4, KeyA: 4, ArrowRight: 8, KeyD: 8, Enter: 16, Space: 16, Escape: 32, KeyP: 32, Digit1: 64, Digit2: 128, Digit3: 256, KeyM: 512 };
  let held = 0, tapped = 0, away = false;
  const inView = () => { const r = canvas.getBoundingClientRect(); return r.bottom > innerHeight * 0.4 && r.top < innerHeight * 0.6; };
  addEventListener('keydown', e => {
    const k = KEY[e.code]; if (!k || e.metaKey || e.ctrlKey || e.altKey || !inView()) return;
    held |= k; tapped |= k; e.preventDefault(); wake();
  });
  addEventListener('keyup', e => { held &= ~(KEY[e.code] || 0); });
  addEventListener('blur', () => { held = 0; });
  const at = e => { const r = canvas.getBoundingClientRect(); return [Math.floor((e.clientX - r.left) * w / r.width), Math.floor((e.clientY - r.top) * h / r.height)]; };
  let finger = null;
  canvas.addEventListener('pointerdown', e => { if (finger !== null) return; finger = e.pointerId; canvas.setPointerCapture(finger); g.hh_touch(...at(e), 1); wake(); });
  canvas.addEventListener('pointermove', e => { if (e.pointerId === finger) g.hh_touch(...at(e), 1); });
  for (const t of ['pointerup', 'pointercancel']) canvas.addEventListener(t, e => { if (e.pointerId === finger) { finger = null; g.hh_touch(...at(e), 0); } });
  canvas.addEventListener('contextmenu', e => e.preventDefault());

  let audio, node;
  function wake() {
    if (audio) { if (audio.state === 'suspended' && !document.hidden) audio.resume(); return; }
    const AC = window.AudioContext || window.webkitAudioContext; if (!AC) return;
    audio = new AC(); node = audio.createScriptProcessor(2048, 0, 1);
    node.onaudioprocess = e => {
      const out = e.outputBuffer.getChannelData(0);
      if (away) { out.fill(0); return; }
      const s = new Int16Array(mem(), g.web_sound(out.length, audio.sampleRate), out.length);
      for (let i = 0; i < out.length; i++) out[i] = s[i] / 32768;
    };
    node.connect(audio.destination);
  }

  function pad() {
    const p = [...(navigator.getGamepads?.() || [])].find(Boolean); if (!p) return 0;
    const b = i => p.buttons[i]?.pressed, x = p.axes[0] || 0, y = p.axes[1] || 0;
    g.hh_stick(Math.round(x * 256), Math.round(y * 256));
    return (b(12) ? 1 : 0) | (b(13) ? 2 : 0) | (b(14) ? 4 : 0) | (b(15) ? 8 : 0) | (b(0) ? 16 : 0) | (b(9) ? 32 : 0);
  }
  const PLAY = 2;
  function hide(v) {
    if (v === away) return; away = v; held = 0;
    if (v && !bot && g.hh_look(0) === PLAY) { g.hh_keys(0); g.hh_tick(); g.hh_keys(32); g.hh_tick(); g.hh_keys(0); }
    if (audio) v ? audio.suspend() : audio.resume();
  }
  document.addEventListener('visibilitychange', () => hide(document.hidden));
  new IntersectionObserver(([e]) => hide(!e.isIntersecting || document.hidden), { threshold: 0.15 }).observe(canvas);

  let last = performance.now(), owed = 0;
  const stats = { frames: 0, slow: 0, worst: 0 };
  function frame(now) {
    requestAnimationFrame(frame);
    owed = Math.min(owed + (now - last) * 0.06, 5); last = now;
    if (away) { owed = 0; return; }
    const t0 = performance.now(), more = pad();
    let ran = false;
    while (owed >= 1) { g.hh_keys(held | tapped | more); g.hh_tick(); tapped = 0; owed--; ran = true; }
    if (!ran) return;
    const p = g.hh_frame();
    if (!image || image.data.buffer !== mem() || image.data.byteOffset !== p) image = new ImageData(new Uint8ClampedArray(mem(), p, w * h * 4), w, h);
    ctx.putImageData(image, 0, 0);
    const ms = performance.now() - t0; stats.frames++; if (ms > 16) stats.slow++; if (ms > stats.worst) stats.worst = ms;
    if (g.hh_look(14)) { const n = g.hh_save(g.web_kept()); try { localStorage.setItem('hohohorde', JSON.stringify([...new Uint8Array(mem(), g.web_kept(), n)])); } catch {} }
  }
  requestAnimationFrame(frame);
  return { g, stats, size: () => [w, h] };
}
