/* menu.h: the screens round the night, and the calls a shell makes. */

static void town_again(void);          /* draw.h: lay the trees out again */
static int tall(void) { return G.vw < 330; }
/* Where choice i of n sits, so a finger and the drawing agree. */
static void slot(int i, int n, int *x, int *y, int *w, int *h) {
    if (tall()) { *w = imin(190, G.vw - 16); *h = 52; *x = (G.vw - *w) / 2; *y = G.vh / 2 - n * 28 + 16 + i * 56; }
    else { *w = imin(118, (G.vw - 24) / n - 6); *h = 104; *x = G.vw / 2 - (n * (*w + 8) - 8) / 2 + i * (*w + 8); *y = G.vh / 2 - 40; }
}
static void door_slot(int i, int *x, int *y, int *w, int *h) { *w = imin(250, G.vw - 16); *h = 32; *x = (G.vw - *w) / 2; *y = G.vh / 2 + 6 + i * 38; }
static void hero_slot(int i, int *x, int *y, int *w, int *h) {
    *w = tall() ? (G.vw - 12) / 3 - 4 : imin(70, (G.vw - 16) / NHERO - 6); *h = 58;
    if (tall()) { *x = 6 + (i % 3) * (*w + 5); *y = G.vh / 2 - 50 + i / 3 * 64; }
    else { *x = G.vw / 2 - (NHERO * (*w + 6) - 6) / 2 + i * (*w + 6); *y = G.vh / 2 - 28; }
}
/* The pause screen's three buttons: go on, sound, leave. */
static void pause_slot(int i, int *x, int *y, int *w, int *h) { *w = imin(150, G.vw - 16); *h = 32; *x = (G.vw - *w) / 2; *y = G.vh / 2 - 30 + i * 40; }
static void paused(void) {
    int go = -1, was = G.sel;
    if (G.pressed & (HH_UP | HH_LEFT)) G.sel = (G.sel + 2) % 3;
    if (G.pressed & (HH_DOWN | HH_RIGHT)) G.sel = (G.sel + 1) % 3;
    if (was != G.sel) sfx(Z_UI);
    if (G.pressed & HH_A) go = G.sel;
    if (G.pressed & HH_B) go = 0;
    for (int i = 0; G.tap && i < 3; i++) { int x, y, w, h; pause_slot(i, &x, &y, &w, &h); if (G.tap_x >= x && G.tap_x < x + w && G.tap_y >= y && G.tap_y < y + h) go = i; }
    if (go < 0) return;
    if (go == 1) { G.sound_off = !G.sound_off; G.dirty = 1; G.sel = 1; }
    else if (go == 0) G.scene = HH_PLAY;
    else { zero(G.e, sizeof G.e); G.crowd = 0; G.boss = 0; G.scene = HH_TITLE; G.card_t = 0; }
    sfx(Z_UI);
}
static int over(int n, int what) {
    for (int i = 0; i < n; i++) {
        int x, y, w, h;
        if (what == HH_CARDS) slot(i, n, &x, &y, &w, &h); else if (what == HH_DOOR) door_slot(i, &x, &y, &w, &h); else hero_slot(i, &x, &y, &w, &h);
        if (G.tap_x >= x && G.tap_x < x + w && G.tap_y >= y && G.tap_y < y + h) return i;
    }
    return -1;
}
static void choose(int n) {                     /* three ways to choose: arrows and A, a number, a finger */
    int go = -1, was = G.sel;
    if (G.pressed & (HH_LEFT | HH_UP)) G.sel = (G.sel + n - 1) % n;
    if (G.pressed & (HH_RIGHT | HH_DOWN)) G.sel = (G.sel + 1) % n;
    if (was != G.sel) sfx(Z_UI);
    if (G.card_t < 24) return;
    if (G.pressed & HH_A) go = G.sel;
    for (int i = 0; i < imin(3, n); i++) if (G.pressed & (HH_1 << i)) go = i;
    if (G.tap && over(n, G.scene) >= 0) go = over(n, G.scene);
    if (go < 0) return;
    sfx(Z_UI);
    if (G.scene == HH_CARDS) take(go); else if (G.scene == HH_DOOR) open_door(go); else { begin(go); town_again(); }
}

void hh_boot(unsigned seed) { zero(&G, sizeof G); G.seed = seed ? seed : 1; G.vw = 480; G.vh = 270; G.camx = 1024 * FX; G.camy = 500 * FX; for (int i = 0; i < 8; i++) rnd(); build_town(); town_again(); }
void hh_size(int w, int h) { G.vw = iclamp(w, 120, HH_MAXW); G.vh = iclamp(h, 120, HH_MAXH); }
void hh_safe(int t, int b, int l, int r) { G.it = iclamp(t, 0, 60); G.ib = iclamp(b, 0, 60); G.il = iclamp(l, 0, 60); G.ir = iclamp(r, 0, 60); }
void hh_keys(unsigned held) { if (held & ~HH_B) G.by_touch = 0; G.held = held; }   /* B alone is also how a phone pauses when you leave */
void hh_stick(int x, int y) { G.stick_x = iclamp(x, -256, 256); G.stick_y = iclamp(y, -256, 256); }
void hh_touch(int x, int y, int down) {
    if (down) G.by_touch = 1;
    if (down && !G.touch_on) { G.touch_ox = x; G.touch_oy = y; }
    if (!down && G.touch_on) { G.tap = 1; G.tap_x = x; G.tap_y = y; }
    G.touch_x = x; G.touch_y = y; G.touch_on = down != 0;
}
void hh_bot(int on) { G.bot = on; }
void hh_tick(void) {
    G.tick++;
    if (G.bot) bot_play();
    G.pressed = G.held & ~G.was; G.was = G.held;
    G.card_t++;
    if (G.pressed & HH_MUTE) { G.sound_off = !G.sound_off; G.dirty = 1; }
    if (G.shake) G.shake--;
    if (G.flash) G.flash--;
    if (G.dark) G.dark--;
    if (G.toast_t) G.toast_t--;
    if (G.street_t) G.street_t--;
    switch (G.scene) {
    case HH_TITLE: if ((G.pressed & HH_A) || G.tap) { G.scene = HH_PICK; G.card_t = 0; sfx(Z_UI); } break;
    case HH_PICK: choose(NHERO); break;
    case HH_PLAY: if ((G.pressed & HH_B) || (G.tap && G.tap_x > G.vw - G.ir - 26 && G.tap_y < G.it + 28)) { G.scene = HH_PAUSE; G.card_t = 0; G.sel = 0; break; } night(); break;
    case HH_GAME: behind_the_door(); break;
    case HH_CARDS: choose(G.offers); break;
    case HH_DOOR: choose(2); break;
    case HH_PAUSE: paused(); break;
    default: if (G.card_t > 40 && ((G.pressed & HH_A) || G.tap)) { G.sel = G.hero; G.scene = HH_PICK; G.card_t = 0; } break;
    }
    G.tap = 0;
}
int hh_look(int what) {
    switch (what) {
    case HH_SCENE: return G.scene;
    case HH_TICKS: return G.tick;
    case HH_HP: return G.hp;
    case HH_LIT: return G.lit;
    case HH_LEVEL: return G.level;
    case HH_KILLS: return G.kills;
    case HH_ENEMIES: return G.crowd;
    case HH_TIME: return G.t;
    case HH_FOUND: return G.found;
    case HH_CAUGHT: return G.nfam;
    case HH_WON: return G.boss_state == B_DEAD;
    case HH_BOSS_HP: return G.boss ? G.e[G.boss - 1].hp : 0;
    case HH_HERO: return G.hero;
    case HH_MUSIC_ON: return !G.sound_off;
    case HH_SAVE_DIRTY: { int d = G.dirty; G.dirty = 0; return d; }
    case HH_SHAKE: return G.shake;
    }
    return 0;
}
int hh_save(unsigned char *o) {
    int v[4] = {G.best, G.wins, G.nights, G.sound_off};
    o[0] = 'H'; o[1] = 1;
    for (int i = 0; i < 16; i++) o[2 + i] = (u8)((u32)v[i / 4] >> (i % 4 * 8));
    return 18;
}
void hh_load(const unsigned char *in, int n) {
    int v[4] = {0, 0, 0, 0};
    if (n < 18 || in[0] != 'H' || in[1] != 1) return;
    for (int i = 0; i < 16; i++) v[i / 4] = (int)((u32)v[i / 4] | (u32)in[2 + i] << (i % 4 * 8));
    G.best = imax(0, v[0]); G.wins = imax(0, v[1]); G.nights = imax(0, v[2]); G.sound_off = v[3] == 1;
}
