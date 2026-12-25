/* doorview.h: the twelve little screens. It reads G.m and never changes it. */

static void arrow_key(int cx, int cy, int d, int c) {       /* 0 right, 1 down, 2 left, 3 up */
    static const signed char X[4] = {1, 0, -1, 0}, Y[4] = {0, 1, 0, -1};
    for (int k = -5; k <= 5; k++) {
        int half = k > 0 ? 6 - k : 1;
        for (int q = -half; q <= half; q++) dot(cx + X[d] * k + Y[d] * q, cy + Y[d] * k + X[d] * q, c);
    }
}
static void answers(int ox, int oy) {
    struct mini *m = &G.m;
    char t[32];
    for (int i = 0; i < 3; i++) {
        int y = oy + 56 + i * 18, right = m->show && i == m->ans, wrong = m->show && i == m->sel && i != m->ans, hot = i == m->sel;
        box(ox + 8, y, MW - 16, 16, hot || right ? C_y : C_s); box(ox + 9, y + 1, MW - 18, 14, right ? C_g : wrong ? C_w : hot ? C_b : C_n);
        if (m->id == M_HAMURAPI) { int n = put_str(t, 0, 32, "HAND OUT "); put_num(t, n, 32, m->opt[i]); centre(ox + MW / 2, y + 4, t, C_i); }
        else if (m->id == M_JOSHEMON) { static const short A[3] = {S_snowball, S_firespark, S_holly}; mid(A[i], 0, ox + 24, y + 8, D_RAW, 0); centre(ox + MW / 2, y + 4, KINDS[i], C_i); }
        else centre(ox + MW / 2, y + 4, (m->id == M_CODA ? CAROL : TONGUE)[m->opt[i]][1], C_i);
    }
}
static void mini_picture(int ox, int oy) {
    struct mini *m = &G.m;
    char t[48]; int n, cx = ox + MW / 2, step = G.tick / 8;
    static const u8 BRICK[4] = {0, C_r, C_g, C_y}, EDGE[4] = {0, C_PP, C_GG, C_c};
    static const short BEAST[3] = {S_snowling, S_firespark, S_pudding};
    switch (m->id) {
    case M_BRICKS:
        for (int i = 0; i < 24; i++) if (m->board[i]) { int x = ox + i % 8 * 22 + 1, y = oy + 10 + i / 8 * 9; box(x, y, 20, 7, BRICK[m->board[i]]); box(x, y, 20, 1, EDGE[m->board[i]]); box(x + 9, y, 2, 7, C_i); }
        box(ox + m->x / FX - 18, oy + 101, 36, 5, C_w); box(ox + m->x / FX - 18, oy + 101, 36, 1, C_o); for (int k = 0; k < 4; k++) box(ox + m->x / FX - 15 + k * 9, oy + 102, 3, 3, C_i);
        mid(S_snowball, G.tick >> 2, ox + m->bx / FX, oy + m->by / FX, D_RAW, 0);
        break;
    case M_SNAKE:
        for (int y = 0; y < SR; y++) for (int x = 0; x < SC; x++) if ((x + y) & 1) box(ox + x * 11, oy + 1 + y * 11, 11, 11, C_d);
        mid(S_note, 0, ox + m->a * 11 + 5, oy + m->b * 11 + 5 + (G.tick >> 3 & 1), D_RAW, 0);
        circle(ox + m->a * 11 + 5, oy + m->b * 11 + 6, 7 + (G.tick / 8 & 1), C_y, 1, 2);
        for (int i = m->len - 1; i >= 0; i--) feet(i ? PALS[(i - 1) & 7] : HERO[G.hero].art, step + i, ox + m->list[i] % SC * 11 + 5, oy + m->list[i] / SC * 11 + 13, 0, D_RAW, 0);
        break;
    case M_TOROID:
        for (int i = 0; i < SC * SR; i++) {
            int x = ox + i % SC * 11, y = oy + 1 + i / SC * 11, next = alive_next(i);
            if (m->board[i]) { box(x + 1, y + 1, 9, 9, next ? C_BB : C_b); box(x + 1, y + 1, 9, 1, C_q); box(x + 1, y + 1, 1, 9, C_q); }
            else if (next) { box(x + 2, y + 2, 7, 7, C_SS); box(x + 3, y + 3, 5, 5, m->clock % 44 > 30 && G.tick & 4 ? C_i : C_TT); }
            else dot(x + 5, y + 5, C_s);
        }
        feet(HERO[G.hero].art, step & 1, ox + m->x * 11 + 5, oy + m->y * 11 + 13, 0, D_RAW, 0);
        break;
    case M_HAMURAPI:
        n = put_num(t, 0, 48, m->a); n = put_str(t, n, 48, " GUESTS EAT "); n = put_num(t, n, 48, m->b); put_str(t, n, 48, " EACH"); centre(cx, oy + 6, t, C_y);
        n = put_num(t, 0, 48, m->c); put_str(t, n, 48, " PUDDINGS. KEEP THE REST"); centre(cx, oy + 17, t, C_i);
        for (int i = 0; i < 8; i++) feet(PALS[i], step + i, ox + 22 + i * 19, oy + 49 - (m->show && m->sel == m->ans ? (step + i) & 1 : 0) * 3, 0, D_RAW, 0);
        answers(ox, oy);
        break;
    case M_JOSHEMON: {
        int catching = m->n >= m->need - 1 && !m->show, bx = cx, by = catching ? oy + 70 : oy + 48;
        box(ox, by - 3, MW, 6, C_d); shadow(S_shadow_l, bx, by);
        if (catching) {
            feet(S_ginger, step & 1, bx, by, 0, D_RAW, 0);
            circle(bx, by - 8, 20, C_GG, 1, 0); circle(bx, by - 8, 8, C_GG, 1, 0); circle(bx, by - 8, imax(3, m->b), m->b > 8 && m->b < 20 ? C_MM : C_o, 2, 0);
            centre(cx, oy + 6, "PRESS BETWEEN THE RINGS", C_y); mid(S_bauble, 0, cx, oy + 98, D_RAW, (const u8[]){C_r, C_w, C_y, C_i, C_i});
        } else {
            n = put_str(t, 0, 48, "A WILD "); n = put_str(t, n, 48, KINDS[m->a]); put_str(t, n, 48, " THING"); centre(cx, oy + 6, t, C_y);
            feet(BEAST[m->a], step & 1, bx + (m->show && m->yes ? (G.tick & 2) - 1 : 0), by, 0, m->show && m->yes & 4 ? -1 : D_RAW, 0);
            answers(ox, oy);
        }
        break; }
    case M_MIRAGE: {
        int off = m->clock * 80 / HZ;
        for (int k = off / 30; k < off / 30 + 8; k++) if (!roof_gap(k)) {
            int x = ox + k * 30 - off, x0 = imax(ox, x), x1 = imin(ox + MW, x + 30);
            if (x1 <= x0) continue;
            box(x0, oy + 78, x1 - x0, 4, C_i); box(x0, oy + 82, x1 - x0, 30, C_w); box(x0, oy + 82, x1 - x0, 1, C_TT);
            for (int w = 8; w < 24; w += 10) if (x + w >= ox && x + w + 4 < ox + MW) box(x + w, oy + 90, 4, 6, (k * 7 + w) % 3 ? C_y : C_n);
        }
        circle(ox + 146, oy + 22, 10, C_c, 10, 0);
        if (m->y > -34 * FX) feet(HERO[G.hero].art, m->y ? 1 : 1 + (G.tick / 5 & 1), ox + 44, oy + 80 - m->y / FX, 0, D_RAW, 0);
        break; }
    case M_RINGTAILS:
        for (int i = 0; i < 40; i++) {
            int b = m->board[i], x = ox + i % 8 * 22, y = oy + i / 8 * 22 + 1;
            if (b > 42) { if (b > 150) { box(x + 3, y + 3, 16, 1, C_w); box(x + 3, y + 18, 16, 1, C_w); } continue; }
            if (b > 28) x += (G.tick & 2) - 1;
            box(x + 1, y + 1, 20, 20, b ? C_h : C_HH); box(x + 1, y + 1, 20, 2, b ? C_HH : C_t); box(x + 1, y + 19, 20, 2, C_w);
            if (b > 6) { for (int k = 0; k < 9; k++) dot(x + 5 + k, y + 6 + k + (k & 1), C_k); }
            if (b > 20) for (int k = 0; k < 8; k++) dot(x + 15 - k, y + 5 + k, C_k);
        }
        for (int i = 0; i < 2; i++) if (m->list[i * 3 + 2] < 4) feet(PALS[i * 3], step + i, ox + m->list[i * 3], oy + m->list[i * 3 + 1] + 5, m->list[i * 3 + 2] == 1, D_RAW, 0);
        feet(HERO[G.hero].art, 1 + (step & 1), ox + m->x / FX, oy + m->y / FX + 5, m->dir, D_RAW, 0);
        break;
    case M_VICE:
        box(ox, oy, MW, MH, C_d); box(ox + 28, oy, 120, MH, C_n); box(ox + 27, oy, 1, MH, C_i); box(ox + 148, oy, 1, MH, C_i);
        for (int y = (m->clock * 2) % 22 - 12; y < MH; y += 22) for (int l = 0; l < 2; l++) { int y0 = imax(0, y), y1 = imin(MH, y + 11); if (y1 > y0) box(ox + 67 + l * 40, oy + y0, 2, y1 - y0, C_y); }
        for (int k = 0; k < 6; k++) if (m->list[k * 2 + 1] < MH + 20) {
            int x = ox + 48 + m->list[k * 2] * 40 - 9, y = m->list[k * 2 + 1] - 13, y0 = imax(0, y), y1 = imin(MH, y + 26), c = (int[]){C_g, C_b, C_v}[k % 3];
            if (y1 <= y0) continue;
            box(x, oy + y0, 18, y1 - y0, c);
            if (y > -4 && y < MH - 12) { box(x + 2, oy + y + 5, 14, 5, C_q); }
            if (y > -20 && y < MH - 26) { box(x + 2, oy + y + 23, 4, 2, C_c); box(x + 12, oy + y + 23, 4, 2, C_c); }
        }
        mid(S_sled, 0, ox + m->bx / FX, oy + 88, D_RAW, 0);
        if (!(m->oops & 4)) feet(HERO[G.hero].art, 1, ox + m->bx / FX, oy + 88, 0, D_RAW, 0);
        box(ox + 28, oy + 107, 120, 5, G.tick & 16 ? C_r : C_BB);                      /* them, right behind you */
        break;
    case M_KEYRATE:
        for (int i = 0; i < m->need; i++) {
            int x = ox + 24 + i % 5 * 32, y = oy + 34 + i / 5 * 38, done = i < m->n, now = i == m->n;
            box(x - 13, y - 13, 26, 27, C_k); box(x - 12, y - 12, 24, 22, done ? C_g : now ? (m->oops & 4 ? C_r : C_y) : C_s); box(x - 12, y + 10, 24, 3, done ? C_GG : now ? C_a : C_n);
            arrow_key(x, y - 1, m->list[i], now ? C_k : C_i);
        }
        break;
    case M_CODA: case M_PATOIS:
        wrapped(cx, oy + 14, MW - 16, (m->id == M_CODA ? CAROL : TONGUE)[m->a][0], C_y, 1);
        for (int i = 0; i < 2; i++) mid(S_note, 0, cx - 60 + i * 120, oy + 40 + (step + i) % 2, D_RAW, 0);
        answers(ox, oy);
        break;
    case M_GASTOWN: {
        int w = 14 - m->n * 2;
        feet(S_clock, 0, cx, oy + 76, 0, D_RAW, (const u8[]){C_HH, C_h, C_h, 128 | C_y, 128 | C_c});
        if (m->yes) for (int k = 0; k < 4; k++) circle(cx - 14 + k * 9, oy + 14 - (16 - m->yes) / 2, 3 + (16 - m->yes) / 3, C_i, 1, 2);
        box(ox + 7, oy + 86, 162, 14, C_k); box(ox + 8, oy + 87, 160, 12, C_n); box(ox + 8 + m->a - w, oy + 87, w * 2, 12, C_g); box(ox + 8 + m->a - w, oy + 87, w * 2, 2, C_GG);
        box(ox + 7 + m->b, oy + 82, 3, 22, C_i); box(ox + 8 + m->b, oy + 82, 1, 22, C_r);
        break; }
    }
}
static void behind_view(void) {
    struct mini *m = &G.m;
    const struct mini_of *of = &MINI[m->id];
    int ox = (G.vw - MW) / 2, oy = (G.vh - MH) / 2, n; char t[24];
    dim();
    panel(ox - 6, oy - 26, MW + 12, MH + 40, 1);
    words(ox, oy - 17, of->name, C_y);
    for (int i = 0; i < m->hp; i++) box(ox + MW - 7 - i * 8, oy - 17, 6, 6, C_r), box(ox + MW - 7 - i * 8, oy - 17, 6, 2, C_PP);
    if (of->need && m->state) { n = put_num(t, 0, 24, m->n); n = put_str(t, n, 24, "/"); put_num(t, n, 24, m->need); words(ox + MW - 34 - wide(t), oy - 17, t, C_MM); }
    box(ox - 1, oy - 1, MW + 2, MH + 2, m->oops & 4 ? C_r : m->yes & 4 ? C_GG : C_k); box(ox, oy, MW, MH, C_n);
    bar(ox, oy + MH + 4, MW, 4, m->t, m->total, m->t < 4 * HZ && G.tick & 8 ? C_o : C_y, C_c);
    if (!m->state) {
        centre(ox + MW / 2, oy + 22, of->name, C_y); wrapped(ox + MW / 2, oy + 42, MW - 20, of->how, C_i, 1);
        if (G.card_t & 16) centre(ox + MW / 2, oy + 82, "READY?", C_MM);
    } else mini_picture(ox, oy);
    if (m->state == 2) { box(ox, oy + 40, MW, 28, m->won ? C_g : C_w); centre(ox + MW / 2, oy + 50, m->won ? "THE DOOR OPENS!" : "NOT THIS TIME", C_i); }
}
