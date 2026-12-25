/* doors.h: behind each door is one of our other games, fifteen seconds of it. Win and the house lights.
 * While you play, the clock runs at half speed and the crowd comes up the path. Random numbers are allowed here.
 */
#define MW 176                  /* the little screen, in art pixels */
#define MH 112
#define SC 16                   /* the boards of Snake and Toroid */
#define SR 10

static const struct mini_of { const char *name, *how; short secs; u8 need, hearts; } MINI[NHOUSE] = {
    [M_BRICKS]   = {"BRICKS", "LEFT AND RIGHT. BREAK EIGHT", 30, 8, 2},
    [M_SNAKE]    = {"SNAKE", "STEER THE CAROL TO FIVE NOTES", 30, 5, 1},
    [M_TOROID]   = {"TOROID", "KEEP OFF THE PALE SQUARES", 13, 0, 1},
    [M_HAMURAPI] = {"HAMURAPI", "FEED EVERYBODY, WASTE NOTHING", 24, 3, 2},
    [M_JOSHEMON] = {"JOSHEMON", "PICK WHAT BEATS IT, THEN CATCH IT", 28, 3, 2},
    [M_MIRAGE]   = {"MIRAGE", "UP TO JUMP THE GAPS", 13, 0, 2},
    [M_RINGTAILS]= {"RINGTAILS", "THE FLOOR CRUMBLES. KEEP MOVING", 11, 0, 1},
    [M_VICE]     = {"VANCOUVER VICE", "LEFT AND RIGHT. LOSE THE COPS", 13, 0, 2},
    [M_KEYRATE]  = {"KEYRATE", "TYPE THE ARROWS, FAST", 14, 10, 0},
    [M_CODA]     = {"CODA", "NAME THE CAROL", 24, 2, 2},
    [M_PATOIS]   = {"PATOIS", "WHO SAYS MERRY CHRISTMAS LIKE THIS?", 24, 2, 2},
    [M_GASTOWN]  = {"GASTOWN", "PRESS IN THE GREEN, THREE TIMES", 20, 3, 3},
};
static const char *const CAROL[10][2] = {
    {"DASHING THROUGH THE SNOW", "JINGLE BELLS"}, {"ALL IS CALM, ALL IS BRIGHT", "SILENT NIGHT"}, {"FA LA LA LA LA", "DECK THE HALLS"},
    {"LET EARTH RECEIVE HER KING", "JOY TO THE WORLD"}, {"BRIGHTLY SHONE THE MOON THAT NIGHT", "GOOD KING WENCESLAS"}, {"O TIDINGS OF COMFORT AND JOY", "GOD REST YE MERRY"},
    {"THE RUNNING OF THE DEER", "THE HOLLY AND THE IVY"}, {"NOW BRING US SOME FIGGY PUDDING", "WE WISH YOU A MERRY XMAS"}, {"FIVE GOLD RINGS", "THE TWELVE DAYS"}, {"O COME LET US ADORE HIM", "O COME ALL YE FAITHFUL"},
};
static const char *const TONGUE[10][2] = {
    {"JOYEUX NOEL", "FRENCH"}, {"FELIZ NAVIDAD", "SPANISH"}, {"FROHE WEIHNACHTEN", "GERMAN"}, {"BUON NATALE", "ITALIAN"}, {"GOD JUL", "SWEDISH"},
    {"MELE KALIKIMAKA", "HAWAIIAN"}, {"NADOLIG LLAWEN", "WELSH"}, {"HYVAA JOULUA", "FINNISH"}, {"VROLIJK KERSTFEEST", "DUTCH"}, {"FELIZ NATAL", "PORTUGUESE"},
};
static const char *const KINDS[3] = {"SNOW", "SPARK", "HOLLY"};      /* snow puts out sparks, sparks burn holly, holly holds back snow */

static int cell_at(int x, int y) { return ((y + SR) % SR) * SC + (x + SC) % SC; }
static int alive_next(int i) {
    int x = i % SC, y = i / SC, n = 0;
    for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) if (a || b) n += G.m.board[cell_at(x + a, y + b)];
    return n == 3 || (n == 2 && G.m.board[i]);
}
static int roof_gap(int k) { return k > 3 && k % 3 == 1 && k % 7 != 2; }        /* roofs are 30 wide; is this one missing? */
static void ask(void) {                     /* a question with three answers, for Hamurapi, Coda and Patois */
    struct mini *m = &G.m;
    m->sel = 0; m->show = 0; m->ans = rnd_n(3);
    if (m->id == M_HAMURAPI) {
        m->a = 11 + rnd_n(20); m->b = 2 + (m->n > 1); m->c = m->a * m->b + 12 + rnd_n(30);     /* guests, puddings each, puddings */
        int v[3] = {m->a * m->b, m->a * m->b - 4 - rnd_n(8), m->c};
        for (int i = 0; i < 3; i++) m->opt[(m->ans + i) % 3] = (short)v[i];
        return;
    }
    int q; do q = rnd_n(10); while (m->used >> q & 1);
    m->used |= 1 << q; m->a = q;
    m->opt[m->ans] = (short)q;
    m->opt[(m->ans + 1) % 3] = (short)((q + 1 + rnd_n(4)) % 10); m->opt[(m->ans + 2) % 3] = (short)((q + 5 + rnd_n(4)) % 10);
}
static void snake_food(void) { struct mini *m = &G.m; for (int ok = 0; !ok;) { m->a = rnd_n(SC); m->b = rnd_n(SR); ok = 1; for (int i = 0; i < m->len; i++) ok &= m->list[i] != m->b * SC + m->a; } }
static void ball_up(void) { struct mini *m = &G.m; m->bx = m->x; m->by = 88 * FX; m->vx = (rnd_n(2) ? 1 : -1) * PXS(50); m->vy = -PXS(105); }
static void wild(void) { G.m.a = rnd_n(3); G.m.ans = (G.m.a + 2) % 3; G.m.sel = 0; G.m.show = 0; }

static void knock(int door) {
    struct mini *m = &G.m;
    int easier = imin(3, G.h[door].tries);
    zero(m, sizeof *m);
    m->id = G.h[door].task; m->hp = MINI[m->id].hearts + (easier > 1); m->need = imax(1, MINI[m->id].need - easier);
    m->total = m->t = MINI[m->id].secs * HZ - (MINI[m->id].need ? 0 : easier * 2 * HZ);
    G.scene = HH_GAME; G.door = door; G.card_t = 0; sfx(Z_BELL);
    m->was = 0xffff;
    switch (m->id) {
    case M_BRICKS: m->x = MW / 2 * FX; for (int i = 0; i < 24; i++) m->board[i] = (u8)(1 + i / 8); ball_up(); break;
    case M_SNAKE: m->len = 3; m->dir = 0; for (int i = 0; i < 3; i++) m->list[i] = (short)(5 * SC + 5 - i); snake_food(); break;
    case M_TOROID: m->x = 8; m->y = 5; for (int i = 0; i < SC * SR; i++) m->board[i] = rnd_n(100) < 30; for (int b = -2; b < 3; b++) for (int a = -2; a < 3; a++) m->board[cell_at(8 + a, 5 + b)] = 0; break;
    case M_JOSHEMON: wild(); break;
    case M_MIRAGE: m->y = 0; break;
    case M_RINGTAILS: m->x = 88 * FX; m->y = 50 * FX; for (int i = 0; i < 2; i++) { m->list[i * 3] = (short)(30 + i * 116); m->list[i * 3 + 1] = (short)(30 + i * 40); } break;
    case M_VICE: m->x = 1; m->bx = 88 * FX; for (int i = 0; i < 6; i++) m->list[i * 2 + 1] = 999; break;
    case M_KEYRATE: for (int i = 0; i < 12; i++) { m->list[i] = (short)rnd_n(4); if (i && m->list[i] == m->list[i - 1]) m->list[i] = (short)((m->list[i] + 1 + rnd_n(3)) & 3); } break;
    case M_GASTOWN: m->a = 60 + rnd_n(50); break;
    default: ask();
    }
}
static int slip(void) { sfx(Z_HURT); G.m.oops = 24; return --G.m.hp <= 0 ? -1 : 0; }      /* one heart gone; -1 when that was the last */
static int score(void) { sfx(Z_GEM); G.m.yes = 16; return ++G.m.n >= G.m.need; }
static int answer(int in) {              /* up, down and A, or 1 2 3, or a finger; -1 while nobody has chosen */
    struct mini *m = &G.m;
    if (in & (HH_UP | HH_LEFT)) { m->sel = (m->sel + 2) % 3; sfx(Z_UI); }
    if (in & (HH_DOWN | HH_RIGHT)) { m->sel = (m->sel + 1) % 3; sfx(Z_UI); }
    for (int i = 0; i < 3; i++) if (in & (HH_1 << i)) { m->sel = i; return i; }
    if (G.tap) { int y = G.tap_y - (G.vh - MH) / 2 - 56; if (y >= 0 && y < 54) return m->sel = y / 18; return -1; }
    return in & HH_A ? m->sel : -1;
}

/* One tick of whichever game it is: 1 won, -1 lost, 0 go on. `held` is down now, `in` was just pressed. */
static int mini_play(int held, int in) {
    struct mini *m = &G.m;
    int side = !!(held & HH_RIGHT) - !!(held & HH_LEFT), down = !!(held & HH_DOWN) - !!(held & HH_UP), got;
    m->clock++;
    switch (m->id) {
    case M_BRICKS:
        m->x = iclamp(m->x + side * PXS(150), 18 * FX, (MW - 18) * FX);
        m->bx += m->vx; m->by += m->vy;
        if (m->bx < 3 * FX || m->bx > (MW - 3) * FX) { m->vx = m->bx < 3 * FX ? iabs(m->vx) : -iabs(m->vx); sfx(Z_UI); }
        if (m->by < 3 * FX) m->vy = iabs(m->vy);
        if (m->vy > 0 && m->by > 98 * FX && m->by < 106 * FX && iabs(m->bx - m->x) < 21 * FX) { m->vy = -iabs(m->vy); m->vx = (m->bx - m->x) / 13; sfx(Z_THROW); }
        if (m->by > MH * FX) { if (slip()) return -1; ball_up(); }
        if (m->by > 10 * FX && m->by < 37 * FX) {
            int i = (m->by / FX - 10) / 9 * 8 + iclamp(m->bx / FX / 22, 0, 7);
            if (m->board[i]) { m->board[i] = 0; m->vy = -m->vy; sfx(Z_HIT); return score(); }
        }
        return 0;
    case M_SNAKE:
        for (int d = 0; d < 4; d++) if (in & (int[]){HH_RIGHT, HH_DOWN, HH_LEFT, HH_UP}[d] && (d ^ m->dir) != 2) m->next = d + 1;
        if (m->clock % 9) return 0;
        if (m->next) m->dir = m->next - 1;
        {
            int x = m->list[0] % SC + (m->dir == 0) - (m->dir == 2), y = m->list[0] / SC + (m->dir == 1) - (m->dir == 3), to = y * SC + x, ate = x == m->a && y == m->b;
            m->next = 0;
            if (x < 0 || y < 0 || x >= SC || y >= SR) return slip();
            for (int i = 0; i < m->len - 1; i++) if (m->list[i] == to) return slip();
            if (ate) m->len++;
            for (int i = m->len - 1; i > 0; i--) m->list[i] = m->list[i - 1];
            m->list[0] = (short)to;
            if (ate) { snake_food(); return score(); }
        }
        return 0;
    case M_TOROID: {
        int x = m->x, y = m->y;
        if (in & HH_LEFT) x--; else if (in & HH_RIGHT) x++; else if (in & HH_UP) y--; else if (in & HH_DOWN) y++;
        if (!m->board[cell_at(x, y)]) { m->x = (x + SC) % SC; m->y = (y + SR) % SR; }
        if (m->clock % 44 == 0) {
            u8 to[SC * SR]; int n = 0;
            for (int i = 0; i < SC * SR; i++) n += to[i] = (u8)alive_next(i);
            for (int i = 0; i < SC * SR; i++) m->board[i] = to[i];
            sfx(Z_UI);
            if (m->board[cell_at(m->x, m->y)]) return slip();
            if (m->clock % 88 == 0) for (int k = -1; k < 2; k++) m->board[cell_at(m->x + k, m->y + (m->clock / 88 & 1 ? 1 : -1))] = 1;      /* three in a row: one will be born on you. Move! */
            if (n < 26) { int gx = m->x + 5 + rnd_n(6), gy = m->y + 3 + rnd_n(4); for (int k = 0; k < 5; k++) m->board[cell_at(gx + "\1\2\0\1\2"[k], gy + "\0\1\2\2\2"[k])] = 1; }     /* another glider */
        }
        return 0; }
    case M_HAMURAPI: case M_CODA: case M_PATOIS:
        if (m->show) { if (--m->show == 0) { if (m->n >= m->need) return 1; if (m->hp <= 0) return -1; ask(); } m->t++; return 0; }
        if ((got = answer(in)) < 0) return 0;
        m->show = 50;
        if (got == m->ans) score(); else slip();
        return 0;
    case M_JOSHEMON:
        if (m->show) { if (--m->show == 0) wild(); m->t++; return 0; }
        if (m->n < m->need - 1) {
            if ((got = answer(in)) < 0) return 0;
            m->show = 40;
            if (got == m->ans) { score(); return 0; }
            return slip();
        }
        m->b = 40 - m->clock % 60 * 40 / 60;              /* the ring closes on it, over and over */
        if (!(in & HH_A) && !G.tap) return 0;
        if (m->b > 8 && m->b < 20) { sfx(Z_BOOM); return score(); }
        return slip();
    case M_MIRAGE: {
        int at = m->clock * 80 / HZ + 44, over = roof_gap(at / 30);
        if ((in & (HH_UP | HH_A) || (G.touch_on && !m->c)) && !m->y && !m->vy) { m->vy = PXS(150); sfx(Z_THROW); }
        m->c = G.touch_on;
        m->y += m->vy;
        if (m->y > 0 || over || m->y < 0) m->vy -= PXS(430) / HZ; 
        if (m->y <= 0 && m->y > -4 * FX && !over && m->vy <= 0) { m->y = 0; m->vy = 0; }
        if (m->y < -40 * FX) { m->y = 46 * FX; m->vy = 0; return slip(); }
        return 0; }
    case M_RINGTAILS: {
        m->x = iclamp(m->x + side * PXS(62), 9 * FX, (MW - 9) * FX); m->y = iclamp(m->y + down * PXS(62), 7 * FX, (MH - 7) * FX);
        if (side) m->dir = side < 0;
        for (int i = 0; i < 40; i++) if (m->board[i]) { m->board[i] += m->board[i] > 42 ? 3 : 1; if (m->board[i] > 200) m->board[i] = 0; }      /* cracks, falls, and is nailed back */
        for (int i = 0; i < 3; i++) {                     /* the other two wander, and break the floor as they go */
            int x = m->x / FX, y = m->y / FX, k;
            if (i) { short *r = &m->list[(i - 1) * 3]; if (r[2] > 3) continue; if (m->clock % 50 == i * 20) r[2] = (short)rnd_n(4); if (m->clock & 1) { r[0] = (short)iclamp(r[0] + (r[2] == 0) - (r[2] == 1), 10, MW - 10); r[1] = (short)iclamp(r[1] + (r[2] == 2) - (r[2] == 3), 8, MH - 8); } x = r[0]; y = r[1]; }
            k = iclamp(y * 5 / MH, 0, 4) * 8 + iclamp(x / 22, 0, 7);
            if (!m->board[k]) m->board[k] = 1;
            if (m->board[k] > 42) { if (!i) return slip(); m->list[(i - 1) * 3 + 2] = 9; sfx(Z_KILL); }        /* down they go */
        }
        return 0; }
    case M_VICE:
        if (in & HH_LEFT) m->x = imax(0, m->x - 1);
        if (in & HH_RIGHT) m->x = imin(2, m->x + 1);
        m->bx += ((48 + m->x * 40) * FX - m->bx) / 5;
        if (m->oops) return 0;
        if (m->clock % 46 == 1) {                          /* one or two cars a row, never three */
            int free = rnd_n(3);
            for (int l = 0, k = 0; l < 3; l++) if (l != free && (rnd_n(3) || l == m->x)) { while (k < 6 && m->list[k * 2 + 1] < MH + 20) k++; if (k < 6) { m->list[k * 2] = (short)l; m->list[k * 2 + 1] = -16; } }
        }
        for (int k = 0; k < 6; k++) if (m->list[k * 2 + 1] < MH + 20) {
            m->list[k * 2 + 1] += 1 + (m->clock & 1);
            if (iabs((48 + m->list[k * 2] * 40) - m->bx / FX) < 17 && iabs(m->list[k * 2 + 1] - 84) < 19) { m->list[k * 2 + 1] = 999; sfx(Z_BOOM); return slip(); }
        }
        return 0;
    case M_KEYRATE:
        for (int d = 0; d < 4; d++) if (in & (int[]){HH_RIGHT, HH_DOWN, HH_LEFT, HH_UP}[d]) { if (m->list[m->n] == d) return score(); m->t = imax(1, m->t - HZ); m->oops = 16; sfx(Z_HURT); }
        return 0;
    case M_GASTOWN:
        m->b = 80 + isin(m->clock * (5 + m->n) / 4) * 76 / 4096;           /* the needle */
        if (!(in & HH_A) && !G.tap) return 0;
        if (iabs(m->b - m->a) > 14 - m->n * 2) return slip();
        sfx(Z_STEAM); m->a = 24 + rnd_n(112);
        return score();
    }
    return 0;
}

/* What a good player would press. The checks and the films use it. It looks and never rolls. */
static int mini_bot(void) {
    struct mini *m = &G.m;
    static const int DIR[4] = {HH_RIGHT, HH_DOWN, HH_LEFT, HH_UP};
    int beat = m->clock % 16 == 0;
    switch (m->id) {
    case M_BRICKS: { int to = m->bx + ((m->clock >> 6 & 1) ? 7 : -7) * FX; return m->x < to - 3 * FX ? HH_RIGHT : m->x > to + 3 * FX ? HH_LEFT : 0; }
    case M_SNAKE: {
        int best = -1, bd = 1 << 20, hx = m->list[0] % SC, hy = m->list[0] / SC;
        for (int d = 0; d < 4; d++) if ((d ^ m->dir) != 2) {
            int x = hx + (d == 0) - (d == 2), y = hy + (d == 1) - (d == 3), c = iabs(x - m->a) + iabs(y - m->b) + (d != m->dir);
            if (x < 0 || y < 0 || x >= SC || y >= SR) continue;
            for (int i = 0; i < m->len; i++) if (m->list[i] == y * SC + x) c += 900;
            if (c < bd) { bd = c; best = d; }
        }
        return best >= 0 && best != m->dir && (m->clock & 1) ? DIR[best] : 0; }
    case M_TOROID: {
        if (m->clock % 11 || !alive_next(cell_at(m->x, m->y))) return 0;
        for (int d = 0; d < 4; d++) { int i = cell_at(m->x + (d == 0) - (d == 2), m->y + (d == 1) - (d == 3)); if (!m->board[i] && !alive_next(i)) return DIR[d]; }
        for (int d = 0; d < 4; d++) if (!m->board[cell_at(m->x + (d == 0) - (d == 2), m->y + (d == 1) - (d == 3))]) return DIR[d];
        return 0; }
    case M_HAMURAPI: case M_CODA: case M_PATOIS: return !m->show && m->clock % 90 > 86 ? HH_1 << m->ans : 0;
    case M_JOSHEMON: return m->show ? 0 : m->n < m->need - 1 ? (m->clock % 70 > 66 ? HH_1 << m->ans : 0) : m->b > 11 && m->b < 17 && m->clock > 60 ? HH_A : 0;
    case M_MIRAGE: return roof_gap((m->clock * 80 / HZ + 49) / 30) && !m->y ? HH_UP : 0;
    case M_RINGTAILS: {
        int x0 = m->x / FX, y0 = m->y / FX, cx = x0 / 22, cy = iclamp(y0 * 5 / MH, 0, 4), best = m->used - 1, top = -1;     /* used: the tile it is heading for */
        int tx = best % 8 * 22 + 11 - x0, ty = best / 8 * 22 + 12 - y0;
        if (best < 0 || (iabs(tx) < 3 && iabs(ty) < 3) || (m->board[best] && best != cy * 8 + cx)) {
            for (int d = 0; d < 4; d++) {
                int x = cx + (d == 0) - (d == 2), y = cy + (d == 1) - (d == 3), v = 0;
                if (x < 0 || y < 0 || x > 7 || y > 4 || m->board[y * 8 + x] > 8) continue;
                if (!m->board[y * 8 + x]) v = 3;
                for (int k = 0; k < 4; k++) { int a = x + (k == 0) - (k == 2), b = y + (k == 1) - (k == 3); if (a >= 0 && b >= 0 && a < 8 && b < 5 && !m->board[b * 8 + a]) v += 2; }
                if (v > top) { top = v; best = y * 8 + x; }
            }
            if (top < 0) best = cy * 8 + cx;
            m->used = best + 1; tx = best % 8 * 22 + 11 - x0; ty = best / 8 * 22 + 12 - y0;
        }
        return (tx > 1 ? HH_RIGHT : tx < -1 ? HH_LEFT : 0) | (ty > 1 ? HH_DOWN : ty < -1 ? HH_UP : 0); }
    case M_VICE: {
        int near[3] = {-99, -99, -99}, want = m->x;
        for (int k = 0; k < 6; k++) if (m->list[k * 2 + 1] < 104) near[m->list[k * 2]] = imax(near[m->list[k * 2]], m->list[k * 2 + 1]);
        for (int l = 0; l < 3; l++) if (near[l] < near[want] && !(iabs(l - m->x) == 2 && near[1] > 50)) want = l;
        return m->clock % 6 < 2 && want != m->x ? want < m->x ? HH_LEFT : HH_RIGHT : 0; }
    case M_KEYRATE: return beat ? DIR[m->list[m->n]] : 0;
    case M_GASTOWN: return iabs(m->b - m->a) < 6 && m->clock > 40 && m->clock % 6 < 3 ? HH_A : 0;
    }
    return 0;
}
static void siege(void) {                /* the crowd comes up the path; you are safe inside */
    G.safe = 60; G.hvx = G.hvy = 0;
    if (G.tick & 1) G.t++;
    index_crowd(); missiles(); crowd();
    if (G.crowd < MAXE - 60) spawns();
    if (G.scene != HH_GAME) G.scene = HH_GAME;
}
static void behind_the_door(void) {
    struct mini *m = &G.m;
    int in, held = (int)G.held, end = 0;
    if (G.stick_x > 130) held |= HH_RIGHT;
    if (G.stick_x < -130) held |= HH_LEFT;
    if (G.stick_y > 130) held |= HH_DOWN;
    if (G.stick_y < -130) held |= HH_UP;
    if (G.touch_on) { int dx = G.touch_x - G.touch_ox, dy = G.touch_y - G.touch_oy; if (iabs(dx) > 9 && iabs(dx) > iabs(dy)) held |= dx < 0 ? HH_LEFT : HH_RIGHT; else if (iabs(dy) > 9) held |= dy < 0 ? HH_UP : HH_DOWN; }
    if (G.bot) held = m->state == 1 ? mini_bot() : 0;
    in = held & ~m->was; m->was = held;
    siege();
    if (m->oops) m->oops--;
    if (m->yes) m->yes--;
    if (m->state == 0) {                  /* the name of the game, and how */
        if (G.card_t > 110 || (G.card_t > 20 && ((in & HH_A) || G.tap))) { m->state = 1; m->was = 0xffff; }
        return;
    }
    if (m->state == 1) {
        end = mini_play(held, in);
        if (!end && --m->t <= 0) end = MINI[m->id].need ? -1 : 1;           /* time up: lost, unless lasting was the point */
        if (end) { m->state = 2; m->won = end > 0; m->show = 0; G.card_t = 0; sfx(m->won ? Z_LEVEL : Z_LOST); }
        return;
    }
    if (G.card_t < 46) return;
    G.scene = HH_PLAY; G.safe = 90; G.touch_on = 0;
    if (m->won) { light(G.door); return; }
    G.h[G.door].tries++; G.h[G.door].prog = 0; G.h[G.door].t = 3 * HZ; say("THE DOOR SHUTS. KNOCK AGAIN");
}
