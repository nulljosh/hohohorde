// The footer: the lamplighter walks down a street with the carol behind, and each house lights as they reach it.
// street.png is the game's own town drawn twice, cold above and warm below; tools/street.py makes it.
const box = document.querySelector('.carol'), canvas = box.firstElementChild, ctx = canvas.getContext('2d');
const LONG = 2048, TALL = 150, TOP = 12, SHOW = 126, FEET = 101, HOUSES = Array.from({ length: 12 }, (_, i) => 85 + i * 170);
const BAYER = [0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5], still = matchMedia('(prefers-reduced-motion: reduce)').matches;
const load = src => new Promise((ok, no) => { const i = new Image(); i.onload = () => ok(i); i.onerror = no; i.src = src; });
const sheet = (w, h) => { const c = document.createElement('canvas'); c.width = w; c.height = h; return c; };
const [street, walkers] = await Promise.all([load('street.png'), load('walkers.png')]);

const discs = new Map();
function disc(r) {                                   // a round light with the game's speckled edge
  if (!discs.has(r)) {
    const c = sheet(r * 2, r * 2), x = c.getContext('2d'), d = x.createImageData(r * 2, r * 2);
    for (let i = 0; i < r * r * 4; i++) {
      const a = i % (r * 2) - r, b = (i / (r * 2) | 0) - r, left = 1 - (a * a + b * b) / (r * r);
      if (left > 0 && left * 40 > BAYER[(b & 3) * 4 + (a & 3)]) d.data[i * 4 + 3] = 255;
    }
    x.putImageData(d, 0, 0); discs.set(r, c);
  }
  return discs.get(r);
}
const drift = sheet(LONG, 12), dx = drift.getContext('2d');   // the snowbank along the top
for (let x = 0; x < LONG; x++) { const a = x / LONG * Math.PI * 2; dx.fillRect(x, 0, 1, Math.round(5 + 3 * Math.sin(a * 9) + 2 * Math.sin(a * 23 + 1))); }

let w = 0, warm, seen = false, last = 0, walked = 150;
const litAt = HOUSES.map(() => -1);
const mod = (a, n) => ((a % n) + n) % n;
function size() {
  const wide = box.clientWidth, s = Math.max(2, Math.round(wide / 480)); if (!wide) return;
  w = Math.min(LONG - 200, Math.ceil(wide / s)); canvas.width = w; canvas.height = SHOW; canvas.style.width = w * s + 'px'; canvas.style.height = SHOW * s + 'px'; warm = sheet(w, SHOW);
  draw(last);
}
function strip(c, row, cam) { const x = mod(cam, LONG); c.drawImage(street, x, row + TOP, w, SHOW, 0, 0, w, SHOW); if (x + w > LONG) c.drawImage(street, 0, row + TOP, w, SHOW, LONG - x, 0, w, SHOW); }
function draw(now) {
  const me = Math.round(w * 0.6), cam = Math.floor(walked) - me, m = warm.getContext('2d'), t = now / 1000;
  strip(ctx, 0, cam);
  m.globalCompositeOperation = 'source-over'; m.clearRect(0, 0, w, SHOW);
  const light = (x, y, r) => { if (r > 1 && x > -r && x < w + r) m.drawImage(disc(r), Math.round(x) - r, y - TOP - r); };
  HOUSES.forEach((h, i) => {
    let x = mod(h - cam + 300, LONG) - 300;
    if (x > me + 6 || x < -130) { litAt[i] = -1; return; }
    if (litAt[i] < 0) litAt[i] = x < me - 6 ? -9 + t - 9 : t;
    const k = Math.min(1, (t - litAt[i]) * 1.6); light(x, 74, Math.round(78 * (1 - (1 - k) ** 3)));
  });
  light(me, FEET - 8, 44 + (Math.floor(t * 9) * 7 % 3));
  m.globalCompositeOperation = 'source-atop'; strip(m, TALL, cam);
  ctx.drawImage(warm, 0, 0);
  const who = (n, x, y) => ctx.drawImage(walkers, n * 28, 0, 28, 34, Math.round(x) - 14, y - TOP - 32, 28, 34), step = Math.floor(walked / 6);
  for (let k = 8; k > 0; k--) {
    const x = me - 6 - k * 21; who(2 + (k - 1) * 2 + (step + k & 1), x, FEET);
    const sing = (t * 0.8 + k * 0.37) % 2; if (sing < 1 && !still) who(18, x + 6, FEET - 8 - Math.round(sing * 16));
  }
  who(step & 1, me, FEET);
  ctx.fillStyle = '#f4faff';
  for (let i = 0; i < w / 7; i++) ctx.fillRect(mod(i * 97 + t * (6 + i % 5) - cam, w) | 0, mod(i * 53 + t * (14 + i % 7 * 3), SHOW) | 0, 1, 1);
  ctx.globalCompositeOperation = 'destination-out'; const x = mod(cam, LONG); ctx.drawImage(drift, -x, 0); ctx.drawImage(drift, LONG - x, 0); ctx.globalCompositeOperation = 'source-over';
}
function frame(now) { if (!seen) return; const dt = Math.min(now - last, 100); if (dt > 30) { walked = (walked + dt * 0.03) % LONG; last = now; draw(now); } requestAnimationFrame(frame); }
new ResizeObserver(size).observe(box);
new IntersectionObserver(([e]) => { const was = seen; seen = e.isIntersecting && !still; if (seen && !was) { last = performance.now(); requestAnimationFrame(frame); } }).observe(box);
