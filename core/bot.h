/* bot.h: plays the whole game, through the same stick and buttons as you. It must not touch the random numbers. */

static int bot_worth(int i) {
    if (i >= I_N) return 0;
    if (i < I_WEAPONS) return G.lv[i] == 5 ? 100 : G.lv[i] ? 60 + G.lv[i] * 4 : 50;
    int w = i - 8;
    if (!G.lv[i] && G.lv[w]) return 72;
    return i == I_TINSEL || i == I_MITTENS ? 52 : i == I_COCOA || i == I_BOOTS ? 48 : 40;
}
static int bot_danger(int x, int y) {
    int sum = 0, nerve = G.hp * 2 > G.maxhp ? 19 : G.hp * 4 > G.maxhp ? 26 : 34;
    NEAR(i, x, y, 40) {
        struct enemy *e = &G.e[i];
        int d = far(e->x, e->y, x, y) - KIND[e->kind].r;
        if (d < nerve) sum += (nerve - imax(0, d)) * (nerve - imax(0, d)) * (e->kind >= K_DRIFT ? 4 : 1);
    }
    for (int i = 0; i < MAXS; i++) if (G.s[i].on && G.s[i].kind == SH_ZAP) { int d = far(G.s[i].x, G.s[i].y, x, y); if (d < 16) sum += (16 - d) * 90; }
    if (life_cell(x / FX / FROST, y / FX / FROST)) sum += 700;
    return sum;
}
static void bot_play(void) {
    G.stick_x = G.stick_y = 0; G.held = 0; G.touch_on = 0;
    if (G.scene != HH_PLAY) {
        int pick = 0;
        if (G.card_t < 40 || (G.tick & 15)) return;
        if (G.scene == HH_CARDS) { for (int i = 1; i < G.offers; i++) if (bot_worth(G.offer[i]) > bot_worth(G.offer[pick])) pick = i; }
        else if (G.scene == HH_DOOR) pick = G.lit & 1;
        else if (G.scene == HH_PICK) { G.sel = G.nights % NHERO; G.held = HH_A; return; }
        else { G.held = G.card_t > 200 || G.scene == HH_TITLE ? HH_A : 0; return; }
        G.held = HH_1 << pick;
        return;
    }
    if (G.tick % 6) { G.stick_x = icos(G.bot_way) / 16; G.stick_y = isin(G.bot_way) / 16; if (G.bot_way < 0) G.stick_x = G.stick_y = 0; return; }
    int gx = G.hx, gy = G.hy, best = -1, bd = 1 << 20, stay = 0;
    for (int i = 0; i < NHOUSE; i++) if (!G.h[i].lit) {
        int d = far(G.hx, G.hy, G.h[i].x, G.h[i].y) - G.h[i].prog;
        if (d < bd) { bd = d; best = i; }
    }
    if (best >= 0) {
        struct house *h = &G.h[best];
        gx = h->x; gy = h->y;
        if (h->task == T_HOLD || h->snuffed) stay = bd < 14;
        else if (h->prog < 3) { int kd = 1 << 20; for (int k = 0; k < 3; k++) if (!h->got[k]) { int d = far(G.hx, G.hy, h->px[k], h->py[k]); if (d < kd) { kd = d; gx = h->px[k]; gy = h->py[k]; } } }
        int away = wdy(G.hy, h->y) / FX, side = wdx(G.hx, h->x) / FX;                /* the door is round the front */
        if (away < -6 && away > -90 && iabs(side) < 46 && iabs(wdx(gx, h->x)) < 40 * FX) { gx = h->x + (side < 0 ? -60 : 60) * FX; gy = away < -50 ? G.hy : h->y; }
    } else if (G.boss) { gx = G.e[G.boss - 1].x; gy = G.e[G.boss - 1].y; stay = far(gx, gy, G.hx, G.hy) < 80; }
    int kd = 1 << 20;                                       /* light and presents on the way */
    for (int i = 0; i < MAXG; i++) if (G.g[i].on && !G.g[i].pull) {
        int d = far(G.g[i].x, G.g[i].y, G.hx, G.hy), w = G.g[i].kind > P_COMET ? 150 : 40;
        if (G.g[i].kind == P_COCOA && G.hp * 2 < G.maxhp) w = 320;
        if (d < w && d < kd && !(stay && d > 24)) { kd = d; gx = G.g[i].x; gy = G.g[i].y; }
    }
    if (kd < 1 << 20) stay = 0;
    int goal = iatan2(wdy(gy, G.hy) / 16, wdx(gx, G.hx) / 16), low = bot_danger(G.hx, G.hy) * 2 + (stay ? 0 : 640), fear = G.hp * 3 < G.maxhp ? 3 : 1;
    int pick = -1;
    low *= fear;
    for (int k = 0; k < 16; k++) {
        int a = k * 16, off = (a - goal) & 255, cost;
        if (off > 128) off = 256 - off;
        cost = (bot_danger(G.hx + icos(a), G.hy + isin(a)) + bot_danger(G.hx + icos(a) * 2, G.hy + isin(a) * 2)) * fear + off * (stay ? 1 : 5) + (stay ? 60 : 0);
        if (cost < low) { low = cost; pick = a; }
    }
    G.bot_way = pick;
    G.stick_x = pick < 0 ? 0 : icos(pick) / 16; G.stick_y = pick < 0 ? 0 : isin(pick) / 16;
}
