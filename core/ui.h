/* ui.h: what is drawn on top. */

static void bar(int x, int y, int w, int h, int v, int max, int c, int hi) {
    box(x - 1, y - 1, w + 2, h + 2, C_k); box(x, y, w, h, C_n);
    int f = iclamp(max ? v * w / max : 0, 0, w);
    box(x, y, f, h, c); box(x, y, f, 1, hi);
}
static void time_words(char *t) {
    int m = imin(360, G.t / (MIDNIGHT / 360)), h = 6 + m / 60, n;
    n = put_num(t, 0, 12, h); n = put_str(t, n, 12, m % 60 < 10 ? ":0" : ":"); n = put_num(t, n, 12, m % 60);
    put_str(t, n, 12, h == 12 ? " AM" : " PM");
}
static void arrow(int wx, int wy, int c, int f) {       /* points at something off the screen, from its edge */
    int x = sx(wx), y = sy(wy), cx = G.vw / 2, cy = G.vh / 2, dx = x - cx, dy = y - cy, mx = cx - 16 - imax(G.il, G.ir), my = cy - 34 - imax(G.it, G.ib);
    if (iabs(dx) < cx - 4 && iabs(dy) < cy - 4) return;
    if (iabs(dx) * my > iabs(dy) * mx) { dy = dy * mx / imax(1, iabs(dx)); dx = dx < 0 ? -mx : mx; } else { dx = dx * my / imax(1, iabs(dy)); dy = dy < 0 ? -my : my; }
    x = cx + dx; y = cy + dy + 6;
    int a = iatan2(dy, dx), p = G.tick / 10 & 1;
    for (int k = 2; k <= 9; k++) for (int s = -(9 - k) * 2 / 3 - 1; s <= (9 - k) * 2 / 3 + 1; s++) {
        int edge = s == -(9 - k) * 2 / 3 - 1 || s == (9 - k) * 2 / 3 + 1 || k == 9 || k == 2;
        dot(x + (icos(a) * (k + p) - isin(a) * s) / 4096, y + (isin(a) * (k + p) + icos(a) * s) / 4096, edge ? C_k : c);
    }
    (void)f;
}
static void hud(void) {
    char t[44]; int n, x, y;
    int w = G.vw, bx = w / 2 - 41, L = G.il, R = w - G.ir, T = G.it, B = G.vh - G.ib;
    box(0, 0, w, 5, C_k); box(0, 0, imin(w, G.xp / 10 * w / (xp_need() * 10)), 4, C_GG); box(0, 0, imin(w, G.xp / 10 * w / (xp_need() * 10)), 1, C_MM);
    bar(L + 6, T + 10, 78, 7, G.hp, G.maxhp, G.hp * 4 < G.maxhp && G.tick & 8 ? C_o : C_r, C_PP);
    n = put_num(t, 0, 20, G.hp); inked(L + 9, T + 10, t, C_i);
    n = put_str(t, 0, 20, "LV "); put_num(t, n, 20, G.level); inked(L + 89, T + 10, t, C_MM);
    x = L + 5; y = T + 21;
    for (int i = 0; i < I_N; i++) if (G.lv[i]) {
        if (i >= I_WEAPONS && y == T + 21) { y = T + 37; x = L + 5; }
        mid(ITEM[i].art, 0, x + 6, y + 6, D_RAW, 0);
        for (int k = 0; k < imin(5, G.lv[i]); k++) dot(x + 2 + k * 2, y + 13, G.lv[i] > 5 ? C_y : C_i);
        x += 15;
    }
    time_words(t);
    if (tall()) bx = R - 88;
    inked(bx + 41 - wide(t) / 2, T + (tall() ? 22 : 9), t, C_c);
    for (int i = 0; i < NHOUSE; i++) {                     /* twelve windows */
        int a = bx + i * 7, b = T + (tall() ? 33 : 20);
        box(a, b, 6, 7, C_k); box(a + 1, b + 1, 4, 5, i < G.lit ? C_y : C_n);
        if (i < G.lit) { dot(a + 1, b + 1, C_c); box(a + 1, b + 5, 4, 1, C_a); }
    }
    box(R - 17, T + 9, 11, 11, C_k); box(R - 14, T + 11, 2, 7, C_i); box(R - 10, T + 11, 2, 7, C_i);
    if (!tall()) { n = put_num(t, 0, 20, G.kills); inked(R - 24 - wide(t), T + 11, t, C_TT); }
    if (G.boss) {
        int bw = imin(220, w - 40), by = T + (tall() ? 62 : 44);
        centre(w / 2, by - 10, "THE SNUFFER", C_q); bar(w / 2 - bw / 2, by, bw, 5, G.e[G.boss - 1].hp, G.boss_max, C_BB, C_q);
        arrow(G.e[G.boss - 1].x, G.e[G.boss - 1].y, C_q, 0);
        if (G.boss_state == B_SNUFF) arrow(G.h[G.boss_goal].x, G.h[G.boss_goal].y, C_r, 0);
    }
    int best = -1, bd = 1 << 20;
    for (int i = 0; i < NHOUSE; i++) if (!G.h[i].lit) { int d = far(G.hx, G.hy, G.h[i].x, G.h[i].y); if (d < bd) { bd = d; best = i; } }
    if (best >= 0 && !(G.boss && G.boss_state == B_SNUFF)) arrow(G.h[best].x, G.h[best].y, C_y, 0);
    for (int i = 0; i < MAXE; i++) if (G.e[i].on && G.e[i].kind >= K_DRIFT && G.e[i].kind < K_SNUFFER) arrow(G.e[i].x, G.e[i].y, C_r, 0);
    if (G.task[0] && !G.toast_t) {
        struct house *h = &G.h[G.doing];
        centre(w / 2, B - 26, DOOR[h->on].name, C_y);
        put_str(t, 0, 44, G.task);
        centre(w / 2, B - 15, t, C_i);
    } else if (G.toast_t) wrapped(w / 2, B - 24, R - L - 16, G.toast, G.toast_t > 200 && G.tick & 2 ? C_i : C_y, 1);
    if (G.street_t && !G.boss) inked(L + 6, B - 13, G.street, G.street_t < 20 ? C_s : C_TT);
    if (G.touch_on) { int k = 22; circle(G.touch_ox, G.touch_oy, k, C_TT, 1, 2); int dx = G.touch_x - G.touch_ox, dy = G.touch_y - G.touch_oy, l = (int)isqrt((u32)(dx * dx + dy * dy)); if (l > k) { dx = dx * k / l; dy = dy * k / l; } circle(G.touch_ox + dx, G.touch_oy + dy, 8, C_y, 3, 0); }
    if (G.t < 6 * HZ && G.nights < 4 && !G.bot && G.scene == HH_PLAY) centre(w / 2, G.vh / 2 + 34, "WALK. YOUR WEAPONS DO THE REST", C_i);
}
#include "doorview.h"
static void cards(void) {
    int top = tall() ? G.vh / 2 - G.offers * 28 - 2 : G.vh / 2 - 60;
    char t[24]; int n = put_str(t, 0, 24, "LEVEL "); put_num(t, n, 24, G.level - G.pending + 1);
    dim(); centre(G.vw / 2, top, t, C_MM);
    for (int i = 0; i < G.offers; i++) {
        int x, y, w, h, k = G.offer[i], hot = i == G.sel;
        slot(i, G.offers, &x, &y, &w, &h);
        if (G.card_t < 14) y += (14 - G.card_t) * (6 + i * 3);
        panel(x, y, w, h, hot);
        if (k >= I_N) { mid(S_cocoa, 0, x + w / 2, y + 20, D_RAW, 0); wrapped(x + w / 2, y + 38, w - 12, "A CUP OF COCOA: +30 HEALTH", C_i, 0); continue; }
        int best = k < I_WEAPONS && G.lv[k] == 5, cx = tall() ? x + 18 : x + w / 2, cy = tall() ? y + 20 : y + 20;
        const char *what = best ? ITEM[k].how : ITEM[k].what;
        if (best) circle(cx, cy, 11 + (G.tick / 6 & 3), C_y, 1, 2);
        mid(ITEM[k].art, 0, cx, cy, D_RAW, 0);
        for (int q = 0; q < 5; q++) box(cx - 12 + q * 5, cy + 11, 4, 3, q < G.lv[k] ? C_y : q == G.lv[k] ? (G.tick & 16 ? C_c : C_a) : C_k);
        if (tall()) { words(x + 36, y + 9, best ? ITEM[k].best : ITEM[k].name, best ? C_y : C_i); wrapped(x + 36, y + 22, w - 44, what, C_TT, 2); }
        else {
            wrapped(cx, y + 42, w - 10, best ? ITEM[k].best : ITEM[k].name, best ? C_y : C_i, 0); n = wrapped(cx, y + 56, w - 14, what, C_TT, 0);
            if (!best && k < I_WEAPONS) {              /* which passive makes it its best */
                int own = G.lv[k + 8] > 0;
                words(x + 9, y + h - 15, own ? "PAIRED" : "WANTS", own ? C_MM : C_SS); mid(ITEM[k + 8].art, 0, x + w - 14, y + h - 12, D_RAW, 0);
            } else if (k >= I_WEAPONS && G.lv[k - 8]) { words(x + 9, y + h - 15, "FITS", C_MM); mid(ITEM[k - 8].art, 0, x + w - 14, y + h - 12, D_RAW, 0); }
        }
    }
}
static void doorstep(void) {
    const struct door *d = &DOOR[G.h[G.door].on];
    char t[40]; int n, y = G.vh / 2;
    dim();
    centre(G.vw / 2, y - 62, d->name, C_y); wrapped(G.vw / 2, y - 47, G.vw - 24, d->line, C_i, 1);
    n = put_num(t, 0, 40, d->folk); put_str(t, n, 40, d->folk == 1 ? " PERSON WARM" : " PEOPLE WARM"); centre(G.vw / 2, y - 26, t, C_o);
    if (G.found && G.found == G.lit) { n = put_str(t, 0, 40, "THE "); n = put_str(t, n, 40, PALNAME[G.pals[G.found - 1].kind]); put_str(t, n, 40, " JOINS THE CAROL"); centre(G.vw / 2, y - 13, t, C_MM); }
    for (int i = 0; i < 2; i++) {
        int x, w, h; door_slot(i, &x, &y, &w, &h); panel(x, y, w, h, i == G.sel);
        wrapped(x + w / 2, y + (wide(i ? d->b : d->a) > w - 14 ? 7 : 12), w - 14, i ? d->b : d->a, i == G.sel ? C_c : C_TT, 0);
    }
}
static void ending(void) {
    int folk = 0, y = G.vh / 2 - 62, won = G.scene == HH_DAWN, n; char t[44];
    for (int i = 0; i < NHOUSE; i++) if (G.h[i].lit) folk += DOOR[G.h[i].on].folk;
    dim();
    centre(G.vw / 2, y, won ? "MORNING" : "THE LAMP WENT OUT", won ? C_y : C_q);
    n = put_num(t, 0, 44, folk); put_str(t, n, 44, folk == 1 ? " PERSON WARM TONIGHT" : " PEOPLE WARM TONIGHT"); centre(G.vw / 2, y + 18, t, C_o);
    wrapped(G.vw / 2, y + 33, imin(260, G.vw - 20), won ? (G.lit >= 12 ? "EVERY WINDOW, EVERY STREET. THEY WILL SING ABOUT THIS ONE." : G.lit > 7 ? "MOST OF THE TOWN IS AT BREAKFAST. SOMEBODY SAVED YOU A PLATE." : "THE SNUFFER IS GONE. THERE ARE STILL DARK HOUSES FOR NEXT YEAR.")
        : G.lit > 7 ? "SO CLOSE. THEY LEFT THE LIGHTS ON FOR YOU." : G.lit ? "THE HOUSES YOU LIT ARE STILL LIT. GO AGAIN." : "THE SNOW COVERS YOUR FOOTPRINTS. GO AGAIN.", C_i, 1);
    n = put_num(t, 0, 44, G.lit); n = put_str(t, n, 44, "/12 HOUSES   "); n = put_num(t, n, 44, G.kills); n = put_str(t, n, 44, " KNOCKED DOWN"); centre(G.vw / 2, y + 66, t, C_TT);
    n = put_str(t, 0, 44, "LEVEL "); n = put_num(t, n, 44, G.level); n = put_str(t, n, 44, "   "); n = put_num(t, n, 44, secs() / 60); n = put_str(t, n, 44, secs() % 60 < 10 ? ":0" : ":"); put_num(t, n, 44, secs() % 60); centre(G.vw / 2, y + 79, t, C_TT);
    n = put_str(t, 0, 44, "BEST NIGHT "); put_num(t, n, 44, G.best); centre(G.vw / 2, y + 96, t, C_y);
    if (G.card_t > 40 && G.tick & 32) centre(G.vw / 2, y + 118, "AGAIN?", C_i);
}
static void pause_menu(void) {
    const char *name[3] = {"GO ON", G.sound_off ? "SOUND: OFF" : "SOUND: ON", "LEAVE THE NIGHT"};
    dim(); centre(G.vw / 2, G.vh / 2 - 48, "PAUSED", C_y);
    for (int i = 0; i < 3; i++) { int x, y, w, h; pause_slot(i, &x, &y, &w, &h); panel(x, y, w, h, i == G.sel); centre(x + w / 2, y + 12, name[i], i == G.sel ? C_c : C_TT); }
}
static void title(void) {
    int s = G.vw < 236 ? S_wordmark2 : S_wordmark, y = G.vh / 5, base = G.vh - G.ib - 40, gap = 22, n = 9, len = n * gap;
    mid(s, 0, G.vw / 2, y + HH_FRAME[HH_FIRST[s]].h / 2 - 8 + (isin(G.tick) >> 11), D_RAW, 0);
    y += HH_FRAME[HH_FIRST[s]].h;
    centre(G.vw / 2, y, "TWELVE HOUSES. ONE LAMP.", C_c); centre(G.vw / 2, y + 11, "THE LONGEST NIGHT.", C_c);
    for (int i = 0; i < n; i++) {                          /* the carol goes by */
        int x = (G.tick / 2 - i * gap) % (G.vw + len); if (x < -20) x += G.vw + len;
        if (x > G.vw + 20) continue;
        shadow(S_shadow_m, x, base);
        if (!i) feet(S_lamplighter, 1 + (G.tick / 8 & 1), x, base + 2, 0, D_RAW, 0); else { feet(PALS[i - 1], G.tick / 7 + i, x, base + 2, 0, D_WARM, 0); if ((G.tick + i * 17) % 70 < 34) mid(S_note, 0, x + 5, base - 20 - (G.tick + i * 17) % 70 / 3, D_RAW, 0); }
    }
    if (G.tick & 32) centre(G.vw / 2, G.vh - G.ib - 22, "START", C_y);
}
static void pick_hero(void) {
    dim();
    centre(G.vw / 2, G.vh / 2 - 74, "WHO CARRIES THE LAMP?", C_y);
    for (int i = 0; i < NHERO; i++) { int x, y, w, h; hero_slot(i, &x, &y, &w, &h); panel(x, y, w, h, i == G.sel); feet(HERO[i].art, i == G.sel ? 1 + (G.tick / 8 & 1) : 0, x + w / 2 - 6, y + 46, 0, D_RAW, 0); mid(ITEM[HERO[i].weapon].art, 0, x + w - 14, y + 40, D_RAW, 0); }
    int y = G.vh / 2 + (tall() ? 82 : 42);
    centre(G.vw / 2, y, HERO[G.sel].name, C_i); centre(G.vw / 2, y + 12, HERO[G.sel].line, C_TT);
}
const unsigned char *hh_frame(void) {
    int cx = G.camx, cy = G.camy;
    if (!town_made) lay_town();
    if (G.shake && G.scene == HH_PLAY) { G.camx += (int)(hash2(G.tick, 5) % (u32)(G.shake * 40 + 1)) - G.shake * 20; G.camy += (int)(hash2(G.tick, 6) % (u32)(G.shake * 40 + 1)) - G.shake * 20; }
    if (G.scene == HH_TITLE || G.scene == HH_PICK) { G.camx = (G.tick * 40) & (WWF - 1); G.camy = (170 - G.vh / 2 + 44) * FX; }
    G.camx &= WWF - 1; G.camy &= WHF - 1;
    palette(); lights(); ground(); world();
    if (G.scene != HH_TITLE && G.scene != HH_PICK) in_the_air();
    weather();
    switch (G.scene) {
    case HH_TITLE: title(); break;
    case HH_PICK: pick_hero(); break;
    case HH_PLAY: hud(); break;
    case HH_CARDS: hud(); cards(); break;
    case HH_DOOR: doorstep(); break;
    case HH_GAME: behind_view(); break;
    case HH_PAUSE: hud(); pause_menu(); break;
    default: ending(); break;
    }
    G.camx = cx; G.camy = cy;
    for (int i = 0, n = G.vw * G.vh; i < n; i++) OUT[i] = LUT[PIX[i]];
    return (const unsigned char *)OUT;
}
unsigned hh_hash(void) { u32 h = 2166136261u; for (int i = 0, n = G.vw * G.vh; i < n; i++) h = (h ^ OUT[i]) * 16777619u; return h; }
