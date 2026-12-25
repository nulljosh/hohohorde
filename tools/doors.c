/* Plays the game behind every door by itself: a good player must win, and pressing nothing must not. doors [picture.ppm] */
#include <stdio.h>
#include "../core/hohohorde.c"
static unsigned char sheet[4 * 200 * 3 * 180][3];
static int visit(int id, u32 seed, int bot, int shot) {
    hh_boot(seed); hh_size(480, 270); begin(0); hh_bot(bot);
    int door = 0; while (G.h[door].task != id) door++;
    G.h[door].on = (u8)id; knock(door);
    int won = -1, stop = 100;
    for (int i = 0; i < 60 * 60 && G.scene == HH_GAME; i++) {
        hh_tick(); if (G.m.state == 2) won = G.m.won;
        if (shot && G.m.state == 1 && G.m.clock == stop) {
            const unsigned char *p = hh_frame();
            for (int y = 0; y < 180; y++) for (int x = 0; x < 200; x++) for (int k = 0; k < 3; k++) sheet[(id / 4 * 180 + y) * 800 + id % 4 * 200 + x][k] = p[((y + 45) * 480 + x + 140) * 4 + k];
        }
    }
    return G.scene == HH_GAME ? -1 : won;
}
int main(int c, char **v) {
    int bad = 0;
    for (int id = 0; id < NHOUSE; id++) {
        int good = 0, idle = 0, stuck = 0;
        for (u32 s = 1; s <= 40; s++) { int r = visit(id, s * 7, 1, s == 3); good += r == 1; stuck += r < 0; r = visit(id, s * 7, 0, 0); idle += r == 1; stuck += r < 0; }
        int ok = good >= 34 && idle <= 6 && !stuck; bad += !ok;
        printf("%s %-15s good player %2d/40, no keys %2d/40%s\n", ok ? "PASS" : "FAIL", MINI[id].name, good, idle, stuck ? ", STUCK" : "");
    }
    if (c > 1) { FILE *f = fopen(v[1], "wb"); fprintf(f, "P6 800 540 255\n"); fwrite(sheet, 1, sizeof sheet, f); fclose(f); }
    return bad != 0;
}
