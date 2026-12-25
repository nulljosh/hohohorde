/* sim.h: the night. Every random number is drawn here, so a seed is a whole run. */

static int area(int r) { return r * (100 + 10 * G.lv[I_COAT]) / 100; }
static int secs(void) { return G.t / HZ; }

static void bit(int x, int y, int n, int col, int speed) {
    for (int i = 0; i < MAXP && n; i++) if (!G.p[i].life) {
        int a = rnd_n(256), v = PXS(speed / 2 + rnd_n(speed));
        struct part *p = &G.p[i];
        p->x = x; p->y = y; p->vx = icos(a) * v / 4096; p->vy = isin(a) * v / 4096;
        p->life = p->max = (u8)(14 + rnd_n(18)); p->col = (u8)col; p->kind = 0; n--;
    }
}
static void number(int x, int y, int n, int col) {
    int busy = 0;
    for (int i = 0; i < MAXPOP; i++) busy += G.pops[i].on;
    if (busy > 9 && col != C_y) return;            /* in a crowd only the big ones are worth reading */
    struct pop *p = &G.pops[G.pop_at++ % MAXPOP];
    p->x = x + rnd_n(8 * FX) - 4 * FX; p->y = y - 8 * FX; p->n = (short)n; p->t = 34; p->col = (u8)col; p->on = 1;
}
static void ripple(int x, int y, int max, int col, int kind, int dmg) {
    for (int i = 0; i < MAXR; i++) if (!G.r[i].on) {
        struct ring *r = &G.r[i];
        r->x = x; r->y = y; r->r = 2; r->max = (short)max; r->col = (u8)col; r->kind = (u8)kind; r->dmg = (short)dmg; r->on = 1; r->thick = kind ? 3 : 2;
        return;
    }
}
static void drop(int x, int y, int kind, int worth) {
    int s = -1, cap = kind <= P_COMET ? 150 : MAXG;          /* past 150 on the ground, light joins light */
    for (int i = 0; i < cap; i++) if (!G.g[i].on) { s = i; break; }
    if (s < 0) {                              /* full: the light goes into one that is already down */
        if (kind <= P_COMET) { s = rnd_n(cap); if (G.g[s].kind <= P_COMET) { G.g[s].worth += (short)worth; return; } }
        s = 0;
    }
    struct gem *g = &G.g[s];
    g->x = x & (WWF - 1); g->y = y & (WHF - 1); g->kind = (u8)kind; g->worth = (short)worth; g->t = 0; g->on = 1; g->pull = 0;
}

/* --- The crowd --- */

/* How hard the night is. Time does it, and so does every house you light: rush, and it catches up with you. */
static int heat(void) { return imax(secs(), secs() / 2 + G.lit * 38); }
static int hp_now(int hp) { int t = heat(); return hp + hp * t / 150 + hp * (t * t / 100) / 900; }
static void edge_of_view(int *x, int *y) {
    int w = G.vw / 2 + 22, h = G.vh / 2 + 26, s = rnd_n(2 * (w + h));
    if (s < 2 * w) { *x = s - w; *y = (rnd() & 1) ? h : -h; }
    else { *x = (rnd() & 1) ? w : -w; *y = s - 2 * w - h; if (*y > h) *y = h; }
    *x = (G.hx + *x * FX) & (WWF - 1); *y = (G.hy + *y * FX) & (WHF - 1);
}
static int add(int kind, int x, int y) {
    for (int i = 0; i < MAXE; i++) if (!G.e[i].on) {
        struct enemy *e = &G.e[i];
        zero(e, sizeof *e);
        e->x = x & (WWF - 1); e->y = y & (WHF - 1); e->kind = (u8)kind; e->on = 1; e->hp = hp_now(KIND[kind].hp); e->t = (short)rnd_n(256);
        G.crowd++;
        return i;
    }
    return -1;
}
static void index_crowd(void) {
    for (int i = 0; i < GW * GH; i++) G.cell[i] = -1;
    for (int i = 0; i < MAXE; i++) if (G.e[i].on) {
        int c = (G.e[i].y / FX / CELL) * GW + G.e[i].x / FX / CELL;
        G.next[i] = G.cell[c]; G.cell[c] = (short)i;
    }
}
/* Calls for every enemy whose cell touches a box of r pixels round x, y. */
#define NEAR(i, px, py, rad) \
    for (int cy_ = ((py) / FX - (rad)) >> 5, cy1_ = ((py) / FX + (rad)) >> 5; cy_ <= cy1_; cy_++) \
        for (int cx_ = ((px) / FX - (rad)) >> 5, cx1_ = ((px) / FX + (rad)) >> 5; cx_ <= cx1_; cx_++) \
            for (int i = G.cell[(cy_ & (GH - 1)) * GW + (cx_ & (GW - 1))], n_; i >= 0 && (n_ = G.next[i], 1); i = n_)

static void kill(int i) {
    struct enemy *e = &G.e[i];
    const struct kind *k = &KIND[e->kind];
    e->on = 0; G.crowd--; G.kills++;
    bit(e->x, e->y, e->kind >= K_DRIFT ? 30 : 5, e->kind == K_COAL ? C_s : e->kind == K_GINGER ? C_t : e->kind == K_NUT ? C_r : C_i, 40);
    sfx(Z_KILL);
    if (e->kind == K_SNUFFER) {
        G.boss = 0; G.boss_state = B_DEAD; G.end_t = 1; G.shake = 40; G.flash = 20; G.hold = 20; sfx(Z_WIN);
        zero(G.frost, sizeof G.frost);
        for (int j = 0; j < MAXE; j++) if (G.e[j].on) { bit(G.e[j].x, G.e[j].y, 2, C_i, 30); G.e[j].on = 0; }
        G.crowd = 0;
        for (int r = 1; r <= 3; r++) ripple(e->x, e->y, 90 * r, r & 1 ? C_y : C_c, 0, 0);
        return;
    }
    if (e->kind >= K_DRIFT) {
        G.shake = 24; G.hold = 8; sfx(Z_BOOM);
        drop(e->x, e->y, P_BAUBLE, e->kind - K_DRIFT);
        for (int j = 0; j < 8; j++) drop(e->x + icos(j * 32) * 16 / 16, e->y + isin(j * 32) * 16 / 16, P_STAR, k->worth / 4);
        ripple(e->x, e->y, 60, C_c, 0, 0);
        return;
    }
    if (G.crowd > 60 && k->worth == 1 && rnd_n(4) == 0) return;
    drop(e->x, e->y, k->worth >= 4 ? P_STAR : P_SPARK, k->worth);
}
static void hit(int i, int dmg, int dx, int dy, int push) {   /* dx, dy out of 4096 */
    struct enemy *e = &G.e[i];
    if (!e->on) return;
    dmg = dmg * (100 + 15 * G.lv[I_TINSEL] + 12 * G.perk[E_MIGHT]) / 100;
    int big = rnd_n(100) < 7;
    if (big) dmg *= 2;
    if (dmg < 1) dmg = 1;
    e->hp -= dmg;
    if (e->kind < K_DRIFT) e->flash = 5; else if (!e->flash) e->flash = 14;      /* big ones blink, or they would be white all night */
    if (e->kind >= K_DRIFT) push /= e->kind == K_SNUFFER ? 12 : 5;
    e->kx += dx * push / 4096; e->ky += dy * push / 4096;
    number(e->x, e->y - KIND[e->kind].r * FX, dmg, big ? C_y : C_i);
    if (e->hp <= 0) kill(i); else sfx(Z_HIT);
}
static void blast(int x, int y, int r, int dmg, int push) {
    NEAR(i, x, y, r + 16) {
        int dx = wdx(G.e[i].x, x) / FX, dy = wdy(G.e[i].y, y) / FX, rr = r + KIND[G.e[i].kind].r, d2 = dx * dx + dy * dy;
        if (d2 < rr * rr) { int a = iatan2(dy, dx); hit(i, dmg, icos(a), isin(a), push); }
    }
}

/* --- You --- */

static void hurt(int dmg) {
    if (G.hurt || G.safe || G.sled || G.end_t) return;
    dmg = dmg * HASTE[G.lv[I_SCARF]] / 256 * 10 / (10 + G.perk[E_GUARD]);
    G.hp -= imax(1, dmg); G.hurt = 28; G.shake = imax(G.shake, 8); sfx(Z_HURT);
    bit(G.hx, G.hy, 6, C_r, 40);
    if (G.hp > 0) return;
    if (G.revive) {
        G.revive--; G.hp = G.maxhp / 2; G.safe = 150; say("THE SPARE LAMP CATCHES!"); G.flash = 14;
        ripple(G.hx, G.hy, 130, C_y, 2, 60);
        return;
    }
    if (!G.stood) {                                /* once a night, the last hit does not land */
        G.stood = 1; G.hp = imax(12, G.maxhp / 8); G.safe = 110; G.hold = 6; G.flash = 8; say("NOT YET.");
        ripple(G.hx, G.hy, 90, C_i, 2, 30); sfx(Z_BOOM);
        return;
    }
    G.hp = 0; G.end_t = 1; sfx(Z_LOST); G.shake = 30; G.hold = 18;
}
static void heal(int n) { G.hp = imin(G.maxhp, G.hp + n); }
static int xp_need(void) { return 5 + (G.level - 1) * 9; }
static void gain(int n) {
    G.glow_got += n; G.xp += n * (100 + 15 * G.lv[I_STOCKING]);
    while (G.xp >= xp_need() * 100) { G.xp -= xp_need() * 100; G.level++; G.pending++; }
}
static void shoot(int x, int y, int a, int v, int dmg, int life, int kind, int pierce) {
    for (int i = 0; i < MAXS; i++) if (!G.s[i].on) {
        struct shot *s = &G.s[i];
        s->x = x; s->y = y; s->vx = icos(a) * PXS(v) / 4096; s->vy = isin(a) * PXS(v) / 4096;
        s->dmg = (short)dmg; s->life = (short)life; s->kind = (u8)kind; s->pierce = (u8)pierce; s->last = -1; s->on = 1; s->spin = 0;
        return;
    }
}
static int nearest(int x, int y, int range, int *out, int n) {
    int got = 0, best[6];
    for (int i = 0; i < MAXE; i++) if (G.e[i].on) {
        int dx = wdx(G.e[i].x, x) / FX, dy = wdy(G.e[i].y, y) / FX, d = dx * dx + dy * dy, j;
        if (d > range * range || (got == n && d >= best[n - 1])) continue;
        if (got < n) got++;
        for (j = got - 1; j > 0 && best[j - 1] > d; j--) { best[j] = best[j - 1]; out[j] = out[j - 1]; }
        best[j] = d; out[j] = i;
    }
    return got;
}
static int angle_to(int i, int x, int y) { return iatan2(wdy(G.e[i].y, y) / 16, wdx(G.e[i].x, x) / 16); }
static int blades(void) { return G.lv[I_HOLLY] > 5 ? 9 : G.lv[I_HOLLY] + 1; }
static int blade_r(void) { return area(G.lv[I_HOLLY] > 5 ? 38 : 28); }
static int hearth_r(void) { return area(20 + 4 * G.lv[I_HEARTH] + (G.lv[I_HEARTH] > 5 ? 8 : 0)); }

static void weapons(void) {
    int near[6], n;
    for (int w = 0; w < I_WEAPONS; w++) {
        int l = G.lv[w], cd = 60;
        if (!l) continue;
        if (w == I_HOLLY) {
            int k = blades(), r = blade_r();
            G.spin += l > 5 ? 5 : 3;
            for (int b = 0; b < k; b++) {
                int a = (G.spin + b * 256 / k) & 255, x = G.hx + icos(a) * r / 16, y = G.hy + isin(a) * r / 16;
                NEAR(i, x, y, 20) {
                    struct enemy *e = &G.e[i];
                    int dx = wdx(e->x, x) / FX, dy = wdy(e->y, y) / FX, rr = 5 + KIND[e->kind].r;
                    if (!e->cd && dx * dx + dy * dy < rr * rr) { e->cd = 21; hit(i, 8 + 4 * l, icos(a), isin(a), 300); }
                }
            }
            continue;
        }
        if (G.cd[w]-- > 0) continue;
        switch (w) {
        case I_SNOWBALL:
            n = nearest(G.hx, G.hy, 190, near, l > 5 ? 5 : (l + 1) / 2);
            if (!n) { G.cd[w] = 6; continue; }
            for (int i = 0; i < n; i++) shoot(G.hx, G.hy - 5 * FX, angle_to(near[i], G.hx, G.hy - 5 * FX), 165, 9 + 4 * l, 80, SH_SNOW, l > 5 ? 6 : l / 2);
            cd = 45; sfx(Z_THROW); break;
        case I_HEARTH: blast(G.hx, G.hy, hearth_r(), (2 + 2 * l) * (l > 5 ? 2 : 1), 40); cd = 24; break;
        case I_SPARKLER:
            n = l > 5 ? 24 : 6 + 2 * l;
            for (int i = 0; i < n; i++) shoot(G.hx, G.hy - 5 * FX, i * 256 / n + G.tick, 105, 8 + 4 * l, 62, SH_FIRE, l > 5 ? 3 : 1);
            cd = 140; sfx(Z_THROW); break;
        case I_CANE: {
            int a = nearest(G.hx, G.hy, 150, near, 1) ? angle_to(near[0], G.hx, G.hy) : G.aim, k = l > 5 ? 3 : l > 3 ? 2 : 1;
            for (int j = 0; j < k; j++) for (int i = 0; i < MAXB; i++) if (!G.c[i].on) {
                int b = a + (j * 2 - (k - 1)) * 14;
                G.c[i].on = 1; G.c[i].back = 0; G.c[i].t = 0; G.c[i].dmg = (short)(12 + 6 * l); G.c[i].x = G.hx; G.c[i].y = G.hy - 5 * FX;
                G.c[i].vx = icos(b) * PXS(150) / 4096; G.c[i].vy = isin(b) * PXS(150) / 4096;
                break;
            }
            cd = 100; sfx(Z_THROW); break; }
        case I_CHESTNUT:
            n = nearest(G.hx, G.hy, 130, near, imin(6, l > 5 ? 5 : (l + 1) / 2 + 1));
            if (!n) { G.cd[w] = 6; continue; }
            for (int j = 0; j < n; j++) for (int i = 0; i < MAXF; i++) if (!G.f[i].on) {
                struct nut *f = &G.f[i]; struct enemy *e = &G.e[near[n - 1 - j]];
                f->on = 1; f->sx = G.hx; f->sy = G.hy; f->x = e->x + rnd_n(9 * FX) - 4 * FX; f->y = e->y + rnd_n(9 * FX) - 4 * FX;
                f->t = 0; f->r = (short)area(18 + 2 * l + (l > 5 ? 12 : 0)); f->dmg = (short)(16 + 8 * l);
                break;
            }
            cd = 110; sfx(Z_THROW); break;
        case I_BELL: ripple(G.hx, G.hy, area(46 + 8 * l), C_y, l > 5 ? 3 : 1, 8 + 6 * l); cd = 190; sfx(Z_BELL); break;
        case I_STAFF: {
            int r = area(32 + 3 * l);
            if (l < 6 && nearest(G.hx, G.hy, r + 14, near, 1)) G.sweep_a = angle_to(near[0], G.hx, G.hy); else G.sweep_a = G.aim;
            G.sweep = 14;
            NEAR(i, G.hx, G.hy, r + 16) {
                int dx = wdx(G.e[i].x, G.hx) / FX, dy = wdy(G.e[i].y, G.hy) / FX, rr = r + KIND[G.e[i].kind].r, a = iatan2(dy, dx);
                int off = (a - G.sweep_a) & 255; if (off > 128) off = 256 - off;
                if (dx * dx + dy * dy < rr * rr && (l > 5 || off < 44)) hit(i, 14 + 7 * l, icos(a), isin(a), 520);
            }
            cd = 62; sfx(Z_THROW); break; }
        }
        G.cd[w] = cd * HASTE[G.lv[I_MITTENS]] / 256 * 10 / (10 + G.perk[E_HASTE]);
    }
}

static void missiles(void) {
    for (int i = 0; i < MAXS; i++) if (G.s[i].on) {
        struct shot *s = &G.s[i];
        s->x = (s->x + s->vx) & (WWF - 1); s->y = (s->y + s->vy) & (WHF - 1); s->spin++;
        if (--s->life <= 0) { s->on = 0; continue; }
        if (s->kind == SH_ZAP) {
            if (far(s->x, s->y, G.hx, G.hy - 4 * FX) < 6) { hurt(s->dmg); s->on = 0; }
            continue;
        }
        NEAR(j, s->x, s->y, 20) {
            struct enemy *e = &G.e[j];
            int dx = wdx(e->x, s->x) / FX, dy = wdy(e->y - 4 * FX, s->y) / FX, rr = KIND[e->kind].r + 3;
            if (j == s->last || dx * dx + dy * dy >= rr * rr) continue;
            hit(j, s->dmg, s->vx * 4, s->vy * 4, 260); s->last = (short)j;
            bit(s->x, s->y, 2, s->kind == SH_SNOW ? C_i : C_y, 26);
            if (s->pierce) s->pierce--; else s->on = 0;
            break;
        }
    }
    for (int i = 0; i < MAXB; i++) if (G.c[i].on) {
        struct cane *c = &G.c[i];
        c->t++;
        if (c->t > 30) {
            int a = iatan2(wdy(G.hy - 5 * FX, c->y) / 16, wdx(G.hx, c->x) / 16), v = PXS(imin(220, 40 + c->t * 3));
            c->vx = icos(a) * v / 4096; c->vy = isin(a) * v / 4096;
            if (far(c->x, c->y, G.hx, G.hy) < 9 || c->t > 260) { c->on = 0; continue; }
        }
        c->x = (c->x + c->vx) & (WWF - 1); c->y = (c->y + c->vy) & (WHF - 1);
        NEAR(j, c->x, c->y, 24) {
            struct enemy *e = &G.e[j];
            int dx = wdx(e->x, c->x) / FX, dy = wdy(e->y, c->y) / FX, rr = area(8) + KIND[e->kind].r;
            if (!e->cd2 && dx * dx + dy * dy < rr * rr) { e->cd2 = 18; hit(j, c->dmg, c->vx * 4, c->vy * 4, 240); }
        }
    }
    for (int i = 0; i < MAXF; i++) if (G.f[i].on && ++G.f[i].t >= 34) {
        G.f[i].on = 0; blast(G.f[i].x, G.f[i].y, G.f[i].r, G.f[i].dmg, 420); ripple(G.f[i].x, G.f[i].y, G.f[i].r, C_a, 0, 0);
        bit(G.f[i].x, G.f[i].y, 8, C_o, 60); G.shake = imax(G.shake, 4); sfx(Z_BOOM);
    }
    for (int i = 0; i < MAXR; i++) if (G.r[i].on) {
        struct ring *r = &G.r[i];
        int was = r->r;
        r->r = (short)(r->r + (r->kind ? 3 : 2) + r->max / 60);
        if (r->kind) NEAR(j, r->x, r->y, r->r + 16) {
            int d = far(G.e[j].x, G.e[j].y, r->x, r->y);
            if (d < was || d >= r->r) continue;
            int a = angle_to(j, r->x, r->y), k = r->kind;
            hit(j, r->dmg, icos(a), isin(a), k == 2 ? 900 : 620);
            if (k == 3 && G.e[j].kind != K_SNUFFER) G.e[j].daze = 80;
        }
        if (r->r >= r->max) r->on = 0;
    }
}

/* --- The town --- */

static void shutter_out(int *x, int *y, int r) {   /* keep out of the houses */
    int col = (*x / FX) / 512, row;
    for (row = 0; row < 3; row++) {
        struct house *h = &G.h[row * 4 + col];
        int dx = wdx(*x, h->x) / FX, dy = wdy(*y, h->y) / FX, half = HH_FRAME[HH_FIRST[h->art]].w / 2 - 1 + r, deep = HH_FRAME[HH_FIRST[h->art]].h - 8;
        if (dx <= -half || dx >= half || dy <= -deep - r || dy >= -5) continue;
        int out = half - iabs(dx), down = -5 - dy, up = dy + deep + r;
        if (down <= out && down <= up) *y += down * FX; else if (up < out) *y -= up * FX; else *x += dx < 0 ? -out * FX : out * FX;
        *x &= WWF - 1; *y &= WHF - 1;
    }
}
static void build_town(void) {
    u8 order[NHOUSE];
    for (int i = 0; i < NHOUSE; i++) order[i] = (u8)i;
    for (int i = NHOUSE - 1; i > 0; i--) { int j = rnd_n(i + 1); u8 t = order[i]; order[i] = order[j]; order[j] = t; }
    for (int i = 0; i < NHOUSE; i++) {
        struct house *h = &G.h[i];
        h->x = (256 + (i % 4) * 512 + rnd_n(161) - 80) * FX; h->y = (ROADY[i / 4] - 22) * FX;
        h->on = order[i]; h->art = (u8)(S_house_a + (order[i] + order[i] / 4) % 4); h->task = (u8)((i + i / 4 + (int)(G.seed & 1)) % 3);
        h->need = h->task == T_HOLD ? 270 : 3;
        for (int k = 0; k < 3; k++) {
            int a = 24 + k * 40 + rnd_n(20), r = 66 + rnd_n(46);
            h->px[k] = (h->x + icos(a) * r / 16) & (WWF - 1); h->py[k] = (h->y + isin(a) * r / 24) & (WHF - 1);
        }
    }
    for (int i = 0; i < NPAL; i++) G.pals[i].kind = (u8)i;
    for (int i = NPAL - 1; i > 0; i--) { int j = rnd_n(i + 1); u8 t = G.pals[i].kind; G.pals[i].kind = G.pals[j].kind; G.pals[j].kind = t; }
}
static void light(int i) {
    struct house *h = &G.h[i];
    int again = h->snuffed;
    h->lit = 1; h->snuffed = 0; h->glow = 0; h->prog = 0; G.lit++;
    ripple(h->x, h->y - 10 * FX, 150, C_y, 2, 30 + secs() / 6); ripple(h->x, h->y - 10 * FX, 110, C_c, 0, 0);
    bit(h->x, h->y - 14 * FX, 24, C_y, 60); G.shake = imax(G.shake, 10); G.flash = 8; sfx(Z_LIT);
    G.hold = 6; G.calm = 200;                      /* the jackpot: every light in view, and room to breathe */
    for (int j = 0; j < MAXG; j++) if (G.g[j].on && G.g[j].kind <= P_COMET && iabs(wdx(G.g[j].x, G.hx)) < 260 * FX && iabs(wdy(G.g[j].y, G.hy)) < 180 * FX) G.g[j].pull = 1;
    if (again) { say("LIT AGAIN!"); return; }
    heal(12);
    if (G.found < NPAL) {
        struct pal *p = &G.pals[G.found++];
        p->found = 1; p->x = h->x; p->y = h->y; p->cd = (short)(40 + G.found * 13); G.order++;
    }
    G.scene = HH_DOOR; G.door = i; G.sel = 0; G.card_t = 0;
}
static void houses(void) {
    G.task[0] = 0; G.doing = -1;
    for (int i = 0; i < NHOUSE; i++) {
        struct house *h = &G.h[i];
        int d = far(G.hx, G.hy, h->x, h->y);
        if (h->lit) {
            int near[1], range = 105 + 30 * G.perk[E_WARM];
            if (h->glow < 60) h->glow++;
            if (h->cd-- <= 0) {
                h->cd = (short)(80 * 10 / (10 + 4 * G.perk[E_LAMPS]));
                if (d < 420 && nearest(h->x, h->y - 16 * FX, range, near, 1))
                    shoot(h->x, h->y - 16 * FX, angle_to(near[0], h->x, h->y - 16 * FX), 150, 12 + secs() / 12, 60, SH_GLOW, 1);
            }
            continue;
        }
        if (h->glow) h->glow--;
        int hold = h->task == T_HOLD || h->snuffed, need = h->snuffed ? 110 : h->need;
        if (d < 100) {
            G.doing = i;
            put_str(G.task, 0, sizeof G.task, hold ? "STAND ON THE STEP" : h->task == T_FETCH ? "BRING THREE PRESENTS" : "RING ALL THREE, QUICKLY");
        }
        if (hold) {
            if (d < 20) { h->prog++; if (G.tick % 6 == 0) bit(h->x, h->y, 1, C_a, 20); if (h->prog >= need) light(i); }
            else if (h->prog && G.tick % 3 == 0) h->prog--;
            continue;
        }
        if (h->prog >= 3) { if (h->task == T_BELLS || d < 22) light(i); continue; }
        if (h->t && !--h->t) { h->prog = 0; h->got[0] = h->got[1] = h->got[2] = 0; say("TOO SLOW. ONCE MORE!"); }
        if (d < 170) for (int k = 0; k < 3; k++) if (!h->got[k] && far(G.hx, G.hy, h->px[k], h->py[k]) < 13) {
            h->got[k] = 1; h->prog++; sfx(h->task == T_BELLS ? Z_BELL : Z_PICK);
            if (h->task == T_BELLS && h->prog == 1) h->t = 10 * HZ;
            ripple(h->px[k], h->py[k], 26, C_y, 0, 0);
            if (h->task == T_FETCH && h->prog == 3) say("NOW TO THE DOOR!");
        }
    }
    if (secs() % 45 == 40 && G.t % HZ == 0) {       /* the Steam Clock lets go */
        ripple(1024 * FX, 512 * FX, 130, C_i, 2, 40 + secs() / 5);
        if (far(G.hx, G.hy, 1024 * FX, 512 * FX) < 300) { sfx(Z_STEAM); G.shake = imax(G.shake, 6); }
    }
}
static void choir(void) {
    int near[1];
    for (int i = 0; i < G.found; i++) {
        struct pal *p = &G.pals[i];
        int at = (G.trail_at - (i + 1) * 9) & (TRAIL - 1), dx = wdx(G.trail[at][0], p->x), dy = wdy(G.trail[at][1], p->y);
        p->x = (p->x + dx / 6) & (WWF - 1); p->y = (p->y + dy / 6) & (WHF - 1);
        if (iabs(dx) > 40) p->face = dx < 0;
        if (p->cd-- > 0) continue;
        p->cd = (short)(110 * 10 / (10 + 4 * G.perk[E_CHOIR]));
        if (nearest(p->x, p->y, 95, near, 1)) shoot(p->x, p->y - 8 * FX, angle_to(near[0], p->x, p->y - 8 * FX), 120, (9 + secs() / 16) * (10 + 5 * G.perk[E_PALS]) / 10, 50, SH_NOTE, 0);
    }
    G.fam_a += 2;
    for (int i = 0; i < G.nfam; i++) {
        int a = (G.fam_a + i * 256 / G.nfam) & 255, x = G.hx + icos(a) * 46 / 16, y = G.hy + isin(a) * 34 / 16;
        if (G.fam_cd[i]-- > 0) continue;
        NEAR(j, x, y, 26) {
            struct enemy *e = &G.e[j];
            int dx = wdx(e->x, x) / FX, dy = wdy(e->y, y) / FX, rr = 12 + KIND[e->kind].r;
            if (dx * dx + dy * dy >= rr * rr) continue;
            blast(x, y, 20, 24 + secs() / 8, 500); ripple(x, y, 20, C_q, 0, 0); G.fam_cd[i] = 40; break;
        }
    }
}

static void collect(void) {
    int reach = 24 * (10 + 4 * G.lv[I_MISTLETOE] + 4 * G.perk[E_REACH]) / 10;
    for (int i = 0; i < MAXG; i++) if (G.g[i].on) {
        struct gem *g = &G.g[i];
        g->t++;
        int dx = wdx(G.hx, g->x), dy = wdy(G.hy - 4 * FX, g->y);
        if (iabs(dx) > 400 * FX) { if (g->t > 3600 && g->kind <= P_COMET) g->on = 0; if (!g->pull) continue; }
        int d = (int)isqrt((u32)((dx / FX) * (dx / FX) + (dy / FX) * (dy / FX)));
        if (g->kind <= P_COMET && !g->pull && d < reach) g->pull = 1;
        if (g->pull) {
            int a = iatan2(dy / 16, dx / 16), v = PXS(imin(300, 60 + g->pull * 8));
            if (g->pull < 60) g->pull++;
            g->x = (g->x + icos(a) * v / 4096) & (WWF - 1); g->y = (g->y + isin(a) * v / 4096) & (WHF - 1);
        }
        if (d >= (g->pull ? 8 : 12)) continue;
        g->on = 0;
        if (g->kind <= P_COMET) { gain(g->worth); sfx(Z_GEM); continue; }
        sfx(Z_PICK); ripple(G.hx, G.hy, 30, C_c, 0, 0);
        switch (g->kind) {
        case P_COCOA: heal(30); say("COCOA"); break;
        case P_MISTLETOE: for (int j = 0; j < MAXG; j++) if (G.g[j].on && G.g[j].kind <= P_COMET) G.g[j].pull = 1; say("EVERY LIGHT COMES TO YOU"); break;
        case P_CRACKER: blast(G.hx, G.hy, 190, 60 + secs() / 2, 900); ripple(G.hx, G.hy, 190, C_y, 0, 0); G.flash = 12; G.shake = 26; sfx(Z_BOOM); say("BANG! EVERYBODY GETS A HAT"); break;
        case P_GIFT: G.pending++; say("A PRESENT, FOR YOU"); break;
        case P_SLED: G.sled = 6 * HZ; sfx(Z_SLED); say("HOLD ON!"); break;
        case P_BAUBLE: if (G.nfam < 3) { G.fam[G.nfam++] = g->worth; say("CAUGHT! IT IS ON YOUR SIDE NOW"); } break;
        }
    }
}

/* --- The Snuffer --- */

static int life_cell(int x, int y) { return G.frost[y & (FH - 1)][x & (FW - 1)] & 1; }
static void frost_step(void) {              /* Conway's rules, on a town that wraps */
    int n = 0;
    if (!G.frost_n) return;
    for (int y = 0; y < FH; y++) for (int x = 0; x < FW; x++) {
        int c = life_cell(x - 1, y - 1) + life_cell(x, y - 1) + life_cell(x + 1, y - 1) + life_cell(x - 1, y) + life_cell(x + 1, y)
              + life_cell(x - 1, y + 1) + life_cell(x, y + 1) + life_cell(x + 1, y + 1);
        if (c == 3 || (c == 2 && (G.frost[y][x] & 1))) G.frost[y][x] |= 2;
    }
    for (int i = 0; i < NHOUSE; i++) if (G.h[i].lit) {        /* lit houses melt it */
        int hx = G.h[i].x / FX / FROST, hy = G.h[i].y / FX / FROST;
        for (int y = -10; y <= 10; y++) for (int x = -10; x <= 10; x++) if (x * x + y * y < 100) G.frost[(hy + y) & (FH - 1)][(hx + x) & (FW - 1)] = 0;
    }
    for (int y = 0; y < FH; y++) for (int x = 0; x < FW; x++) { G.frost[y][x] = (u8)((G.frost[y][x] >> 1) & 1); n += G.frost[y][x]; }
    G.frost_n = n;
}
static void glider(int x, int y, int dx, int dy) {
    static const u8 P[5][2] = {{1, 0}, {2, 1}, {0, 2}, {1, 2}, {2, 2}};
    int cx = x / FX / FROST, cy = y / FX / FROST;
    for (int i = 0; i < 5; i++) G.frost[(cy + (dy < 0 ? -P[i][1] : P[i][1])) & (FH - 1)][(cx + (dx < 0 ? -P[i][0] : P[i][0])) & (FW - 1)] = 1;
    G.frost_n += 5;
}
static void boss_arrives(void) {
    int i, x, y;
    for (i = 0; i < MAXE; i++) if (G.e[i].on && G.e[i].kind < K_DRIFT) { G.e[i].on = 0; G.crowd--; bit(G.e[i].x, G.e[i].y, 1, C_i, 20); }
    edge_of_view(&x, &y);
    i = add(K_SNUFFER, x, G.hy - G.vh / 5 * FX);
    if (i < 0) return;
    G.e[i].x = G.hx; G.e[i].hp = G.boss_max = 9000 + 420 * G.level + 500 * (NHOUSE - G.lit); G.boss = i + 1; G.boss_state = B_IN; G.boss_t = 0;
    G.shake = 40; G.dark = 60; say("THE SNUFFER"); sfx(Z_BOSS);
}
static void boss_step(void) {
    struct enemy *e = &G.e[G.boss - 1];
    int d = far(e->x, e->y, G.hx, G.hy), a = iatan2(wdy(G.hy, e->y) / 16, wdx(G.hx, e->x) / 16), v = 0, angry = e->hp < G.boss_max / 2;
    G.boss_t++;
    e->face = wdx(G.hx, e->x) < 0;
    switch (G.boss_state) {
    case B_IN: if (G.boss_t > 110) { G.boss_state = B_WALK; G.boss_t = 0; } break;
    case B_WALK:
        v = angry ? 34 : 27;
        if (d > 330) { int x, y; edge_of_view(&x, &y); e->x = x; e->y = y; }
        if (G.boss_t < (angry ? 110 : 170)) break;
        G.boss_t = 0; G.boss_plan++;
        switch (G.boss_plan & 3) {
        case 0: G.boss_state = B_CALL; break;
        case 1: G.boss_state = B_FROST; break;
        case 2: G.boss_state = B_WARN; break;
        default: {
            int best = -1, bd = 1 << 20;
            for (int i = 0; i < NHOUSE; i++) if (G.h[i].lit) { int q = far(e->x, e->y, G.h[i].x, G.h[i].y); if (q < bd) { bd = q; best = i; } }
            if (best < 0) { G.boss_state = B_WARN; break; }
            G.boss_state = B_SNUFF; G.boss_goal = best;
            int n = put_str(G.toast, 0, sizeof G.toast, "HE IS GOING FOR "); put_str(G.toast, n, sizeof G.toast, DOOR[G.h[best].on].name); G.toast_t = 210;
        } }
        break;
    case B_SNUFF: {
        struct house *h = &G.h[G.boss_goal];
        if (!h->lit || G.boss_t > 900) { G.boss_state = B_WALK; G.boss_t = 0; break; }
        if (far(e->x, e->y, h->x, h->y) > 16) { v = 58; a = iatan2(wdy(h->y, e->y) / 16, wdx(h->x, e->x) / 16); break; }
        if (h->hard++ < (u8)(120 + 40 * imin(3, G.perk[E_SHUTTER]))) break;
        h->hard = 0; h->lit = 0; h->snuffed = 1; h->prog = 0; G.lit--; G.dark = 40; sfx(Z_SNUFF); say("SNUFFED OUT. LIGHT IT AGAIN!");
        e->hp = imin(G.boss_max, e->hp + G.boss_max / 16); G.boss_state = B_WALK; G.boss_t = 0;
        break; }
    case B_FROST:
        if (G.boss_t == 30) {
            int n = angry ? 6 : 4;
            for (int i = 0; i < n; i++) { int b = a + (i - n / 2) * 24; glider(e->x + icos(b) * 3, e->y + isin(b) * 3, icos(b), isin(b)); }
            for (int i = 0; i < (angry ? 14 : 9); i++) shoot(e->x, e->y - 20 * FX, i * 256 / (angry ? 14 : 9) + G.boss_plan * 7, 62, 14, 190, SH_ZAP, 0);
            sfx(Z_STEAM);
        }
        if (G.boss_t > 70) { G.boss_state = B_WALK; G.boss_t = 0; }
        break;
    case B_WARN:
        if (G.boss_t == 1) { G.boss_vx = icos(a) * PXS(175) / 4096; G.boss_vy = isin(a) * PXS(175) / 4096; sfx(Z_BELL); }
        if (G.boss_t > 42) { G.boss_state = B_CHARGE; G.boss_t = 0; G.shake = 10; }
        break;
    case B_CHARGE:
        e->x = (e->x + G.boss_vx) & (WWF - 1); e->y = (e->y + G.boss_vy) & (WHF - 1);
        if (G.boss_t % 4 == 0) bit(e->x, e->y, 2, C_i, 30);
        if (G.boss_t > 56) { G.boss_state = B_WALK; G.boss_t = 0; }
        break;
    case B_CALL:
        if (G.boss_t == 20) {
            int n = angry ? 22 : 14;
            for (int i = 0; i < n; i++) add(i % 5 == 0 ? K_NUT : i & 1 ? K_COAL : K_FLURRY, e->x + icos(i * 256 / n) * 4, e->y + isin(i * 256 / n) * 4);
            sfx(Z_BOSS); G.shake = 10;
        }
        if (G.boss_t > 60) { G.boss_state = B_WALK; G.boss_t = 0; }
        break;
    }
    e->x = (e->x + icos(a) * PXS(v) / 4096) & (WWF - 1); e->y = (e->y + isin(a) * PXS(v) / 4096) & (WHF - 1);
}

static void crowd(void) {
    for (int i = 0; i < MAXE; i++) if (G.e[i].on) {
        struct enemy *e = &G.e[i];
        const struct kind *k = &KIND[e->kind];
        if (e->flash) e->flash--;
        if (e->bite) e->bite--;
        if (e->cd) e->cd--;
        if (e->cd2) e->cd2--;
        e->t++;
        if (e->kx || e->ky) { e->x += e->kx; e->y += e->ky; e->kx = e->kx * 13 / 16; e->ky = e->ky * 13 / 16; }
        int dx = wdx(G.hx, e->x), dy = wdy(G.hy, e->y);
        if (e->kind != K_SNUFFER) {
            if (iabs(dx) > (G.vw / 2 + 90) * FX || iabs(dy) > (G.vh / 2 + 90) * FX) {
                int x, y; edge_of_view(&x, &y); e->x = x; e->y = y; continue;
            }
            if (e->daze) e->daze--;
            else {
                if (((i ^ G.tick) & 3) == 0) {
                    int a = iatan2(dy / 16, dx / 16), v = PXS(k->speed);
                    if (e->kind == K_FLURRY) a += isin(e->t * 3) * 34 / 4096;
                    if (e->kind == K_WREATH || e->kind == K_DRIFT) v = v * (e->t % 240 < 60 ? 26 : 8) / 10;
                    if (e->kind == K_FRUITCAKE) v = e->t % 90 < 45 ? v * 2 : 0;
                    if (e->kind == K_COAL) v = (e->t & 31) < 18 ? v * 3 / 2 : 0;
                    e->dx = icos(a) * v / 4096; e->dy = isin(a) * v / 4096; e->face = dx < 0;
                }
                e->x += e->dx; e->y += e->dy;
            }
            for (int j = G.next[i], n = 0; j >= 0 && n < 5; j = G.next[j], n++) if (G.e[j].on) {   /* elbow room */
                int ax = wdx(e->x, G.e[j].x), ay = wdy(e->y, G.e[j].y), rr = (k->r + KIND[G.e[j].kind].r) * FX * 3 / 4;
                if (iabs(ax) + iabs(ay) >= rr) continue;
                int px = ax < 0 ? -50 : 50, py = ay < 0 ? -50 : 50;
                e->x += px; e->y += py; if (G.e[j].kind != K_SNUFFER) { G.e[j].x = (G.e[j].x - px) & (WWF - 1); G.e[j].y = (G.e[j].y - py) & (WHF - 1); }
            }
            e->x &= WWF - 1; e->y &= WHF - 1;
            if (e->kind != K_FLURRY) shutter_out(&e->x, &e->y, 0);
        }
        e->x &= WWF - 1; e->y &= WHF - 1;
        dx /= FX; dy /= FX;
        int rr = k->r + (G.sled ? 14 : 5);
        if (dx * dx + dy * dy >= rr * rr || (G.boss && i == G.boss - 1 && G.boss_state == B_IN)) continue;
        if (G.sled) { if (!e->cd2) { e->cd2 = 20; hit(i, 60 + secs() / 2, -dx * 200, -dy * 200, 900); G.shake = imax(G.shake, 3); } }
        else if (!e->bite && !e->daze) { e->bite = 40; hurt(k->dmg + k->dmg * heat() / 700); }
    }
}
static void spawns(void) {
    int t = heat(), want = imin(MAXE - 40, 12 + t * 46 / 100 + G.lit * 3);
    if (G.boss) want = 60;
    if (G.calm > 0 && (--G.calm & 3)) return;
    if (G.elites < 3 && G.lit >= 3 * (G.elites + 1) && secs() >= 95 + 100 * G.elites && !G.boss) {     /* one for every three houses */
        int x, y; edge_of_view(&x, &y);
        if (add(K_DRIFT + G.elites, x, y) >= 0) { say(ELITE[G.elites]); G.elites++; sfx(Z_BOSS); G.shake = 20; }
    }
    if (--G.spawn_cd <= 0) {
        G.spawn_cd = 18;
        for (int n = 2 + t / 45; n > 0 && G.crowd < want; n--) {
            int x, y, r = rnd_n(100), k = K_SNOWLING;
            if (t > 25 && r < 22) k = K_FLURRY;
            else if (t > 60 && r < 42) k = K_COAL;
            else if (t > 110 && r < 68) k = K_GINGER;
            else if (t > 190 && r < 80) k = K_PUDDING;
            else if (t > 280 && r < 92) k = K_NUT;
            edge_of_view(&x, &y); add(k, x, y);
        }
    }
    if (--G.flock_cd <= 0 && !G.boss) {
        int x, y; edge_of_view(&x, &y); G.flock_cd = 35 * HZ;
        for (int n = 12 + t / 25; n > 0; n--) add(K_FLURRY, x + rnd_n(50 * FX) - 25 * FX, y + rnd_n(50 * FX) - 25 * FX);
    }
    if (--G.pickup_cd <= 0) {
        int a = rnd_n(256), r = rnd_n(10), k = r < 4 + 2 * G.perk[E_COCOA] ? P_COCOA : r < 8 ? P_MISTLETOE : P_CRACKER;
        drop(G.hx + icos(a) * 7, G.hy + isin(a) * 5, k, 0); G.pickup_cd = 20 * HZ;
    }
    if (--G.sled_cd <= 0) { int a = rnd_n(256); drop(G.hx + icos(a) * 9, G.hy + isin(a) * 6, P_SLED, 0); G.sled_cd = 75 * HZ * 10 / (10 + 6 * G.perk[E_SLEDS]); }
}

/* --- Cards --- */

static int full(int from, int to) { int n = 0; for (int i = from; i < to; i++) n += G.lv[i] > 0; return n >= 4; }
static int can(int i) {
    if (i < I_WEAPONS) return G.lv[i] ? G.lv[i] < 5 || (G.lv[i] == 5 && G.lv[i + 8]) : !full(0, I_WEAPONS);
    return G.lv[i] ? G.lv[i] < 5 : !full(I_WEAPONS, I_N);
}
static void deal(void) {
    G.offers = 0;
    for (int i = 0; i < I_WEAPONS && G.offers < 3; i++) if (G.lv[i] == 5 && G.lv[i + 8]) G.offer[G.offers++] = (u8)i;
    for (int tries = 0; tries < 90 && G.offers < 3; tries++) {
        int i = rnd_n(I_N), dup = 0;
        for (int j = 0; j < G.offers; j++) dup |= G.offer[j] == i;
        if (!dup && can(i)) G.offer[G.offers++] = (u8)i;
    }
    if (!G.offers) G.offer[G.offers++] = I_N;             /* nothing left to learn: cocoa */
    G.scene = HH_CARDS; G.sel = 0; G.card_t = 0; sfx(Z_LEVEL);
}
static void take(int n) {
    int i = G.offer[n];
    G.pending--; G.scene = HH_PLAY; G.safe = imax(G.safe, 60);
    if (i >= I_N) { heal(30); return; }
    G.lv[i]++;
    if (i < I_WEAPONS && G.lv[i] == 6) { say(ITEM[i].best); G.flash = 14; ripple(G.hx, G.hy, 120, C_y, 2, 60); sfx(Z_LIT); }
    if (i == I_COCOA) { G.maxhp += 20; heal(20); }
}
static void open_door(int side) {
    const struct door *d = &DOOR[G.h[G.door].on];
    int e = side ? d->eb : d->ea;
    G.perk[e]++; G.scene = HH_PLAY; G.safe = 60;
    if (e == E_FEAST) { G.maxhp += 20; G.hp = G.maxhp; }
    if (e == E_LEARN) G.pending++;
    if (e == E_REVIVE) G.revive++;
    if (G.lit >= NHOUSE && !G.late) { G.late = 1; say("EVERY WINDOW IS LIT"); }
}

/* --- One tick --- */

static void begin(int hero) {
    int keep[] = {G.best, G.wins, G.nights, G.sound_off, G.seen, G.vw, G.vh, G.bot, G.tick};
    u32 seed = G.seed, held = G.held;
    zero(&G, sizeof G);
    G.best = keep[0]; G.wins = keep[1]; G.nights = keep[2] + 1; G.sound_off = keep[3]; G.seen = keep[4]; G.vw = keep[5]; G.vh = keep[6]; G.bot = keep[7]; G.tick = keep[8];
    G.seed = seed; G.held = G.was = held; G.dirty = 1;
    G.hero = hero; G.hx = 1140 * FX; G.hy = 520 * FX; G.maxhp = G.hp = HERO[hero].hp; G.level = 1; G.aim = 64; G.lv[HERO[hero].weapon] = 1;
    G.camx = G.hx; G.camy = G.hy; G.flock_cd = 45 * HZ; G.pickup_cd = 14 * HZ; G.sled_cd = 50 * HZ; G.calm = 90; G.safe = 90; G.doing = -1; G.street_id = -1;
    for (int i = 0; i < TRAIL; i++) { G.trail[i][0] = G.hx; G.trail[i][1] = G.hy; }
    for (int i = 0; i < 3; i++) G.fam_cd[i] = i * 12;
    build_town();
    G.h[6].x = 1236 * FX; G.h[6].task = T_HOLD; G.h[6].need = 170;            /* the first house is close, and only asks you to stand there */
    for (int i = 0; i < 12; i++) { int j = add(K_SNOWLING, G.hx - (90 + i % 4 * 14) * FX, G.hy + (i / 4 * 22 - 22 + i % 2 * 8) * FX); if (j >= 0) G.e[j].hp = 5; }
    G.scene = HH_PLAY; say("LIGHT TWELVE HOUSES");
}
static void walk(void) {
    int mx = G.stick_x, my = G.stick_y, l;
    if (G.held & HH_LEFT) mx = -256;
    if (G.held & HH_RIGHT) mx = 256;
    if (G.held & HH_UP) my = -256;
    if (G.held & HH_DOWN) my = 256;
    if (G.touch_on) { mx = (G.touch_x - G.touch_ox) * 12; my = (G.touch_y - G.touch_oy) * 12; }
    l = (int)isqrt((u32)(mx * mx + my * my));
    if (l < 40) mx = my = 0; else if (l > 256) { mx = mx * 256 / l; my = my * 256 / l; }
    int v = PXS(55) * HERO[G.hero].speed / 100 * (100 + 8 * G.lv[I_BOOTS] + 8 * G.perk[E_SPEED]) / 100, soft = G.sled ? 10 : 3;
    if (G.sled) { v = PXS(130); G.sled--; if (!G.sled) G.safe = 45; if (!mx && !my) { mx = icos(G.aim) / 16; my = isin(G.aim) / 16; } }
    if (G.frost[(G.hy / FX / FROST) & (FH - 1)][(G.hx / FX / FROST) & (FW - 1)] & 1) { v = v * 6 / 10; if (++G.chill % 30 == 0) hurt(6); }
    G.hvx += (mx * v / 256 - G.hvx) / soft; G.hvy += (my * v / 256 - G.hvy) / soft;
    if (!mx && iabs(G.hvx) < 8) G.hvx = 0;
    if (!my && iabs(G.hvy) < 8) G.hvy = 0;
    G.hx = (G.hx + G.hvx) & (WWF - 1); G.hy = (G.hy + G.hvy) & (WHF - 1);
    shutter_out(&G.hx, &G.hy, 4);
    if (mx || my) {
        G.aim = iatan2(my, mx); G.walk++; if (iabs(mx) > 40) G.flip = mx < 0;
        if (G.tick % 2 == 0) { G.trail_at = (G.trail_at + 1) & (TRAIL - 1); G.trail[G.trail_at][0] = G.hx; G.trail[G.trail_at][1] = G.hy; }
    } else G.walk = 0;
    for (int i = 0, id = -1; i < 4; i++) {                 /* which street is this? */
        if (iabs(wdx(G.hx, i * 512 * FX)) < 30 * FX) id = i;
        if (i < 3 && iabs(wdy(G.hy, ROADY[i] * FX)) < 30 * FX && id < 0) id = 4 + i;
        if (i == 3 && id >= 0 && id != G.street_id) { G.street_id = id; G.street_t = 150; put_str(G.street, 0, sizeof G.street, id < 4 ? AVENUE[id] : ROAD[id - 4]); }
    }
}
static void night(void) {
    if (G.hold) { G.hold--; return; }
    if (G.end_t) {
        if (++G.end_t == 100) {
            int won = G.boss_state == B_DEAD, score = G.lit * 100 + G.kills / 10 + won * 500;
            G.scene = won ? HH_DAWN : HH_LOST; G.card_t = 0; G.sel = 0; G.dirty = 1;
            if (score > G.best) G.best = score;
            if (won) G.wins++;
        }
    } else {
        G.t++;
        walk();
        if (G.hurt) G.hurt--;
        if (G.safe) G.safe--;
        if (G.lv[I_COCOA] && G.t % (300 / G.lv[I_COCOA]) == 0) heal(1);
    }
    index_crowd();
    if (!G.end_t) { weapons(); choir(); houses(); }
    missiles();
    if (G.boss) boss_step();
    crowd();
    if (!G.end_t) { spawns(); collect(); }
    if (G.sweep) G.sweep--;
    if (G.frost_n && ++G.frost_cd >= 11) { G.frost_cd = 0; frost_step(); }
    if (!G.boss && G.boss_state == B_IN && G.scene == HH_PLAY && !G.end_t && (G.t >= MIDNIGHT || (G.late && ++G.late > 240))) boss_arrives();
    for (int i = 0; i < MAXP; i++) if (G.p[i].life) {
        struct part *p = &G.p[i];
        p->life--; p->x = (p->x + p->vx) & (WWF - 1); p->y = (p->y + p->vy) & (WHF - 1); p->vx = p->vx * 15 / 16; p->vy = p->vy * 15 / 16;
    }
    for (int i = 0; i < MAXPOP; i++) if (G.pops[i].on) { G.pops[i].y -= 70; if (--G.pops[i].t <= 0) G.pops[i].on = 0; }
    G.camx = (G.camx + (wdx(G.hx, G.camx) + G.hvx * 14) / 10) & (WWF - 1); G.camy = (G.camy + (wdy(G.hy, G.camy) + G.hvy * 14) / 10) & (WHF - 1);
    if (G.scene == HH_PLAY && G.pending && !G.end_t) deal();
}
