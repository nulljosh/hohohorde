/* Plays whole nights with no window and says PASS or FAIL. Usage: check [nights] [first seed] */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../core/hohohorde.c"

static int fails;
static void want(int ok, const char *what) { printf("%s %s\n", ok ? "PASS" : "FAIL", what); fails += !ok; }
static u32 sum_state(void) { u32 h = 2166136261u; const u8 *p = (const u8 *)&G; for (u32 i = 0; i < sizeof G; i++) h = (h ^ p[i]) * 16777619u; return h; }
static int sane(void) {
    int n = 0;
    for (int i = 0; i < MAXE; i++) if (G.e[i].on) { n++; if (G.e[i].x < 0 || G.e[i].x >= WWF || G.e[i].y < 0 || G.e[i].y >= WHF) return 0; }
    return n == G.crowd && G.hx >= 0 && G.hx < WWF && G.hy >= 0 && G.hy < WHF && G.hp <= G.maxhp && G.lit >= 0 && G.lit <= NHOUSE;
}
static int run(u32 seed, int hero, int loud, int *top) {
    hh_boot(seed); hh_bot(1); begin(hero);
    int ok = 1, peak = 0, last = 0, twelve = 0, boss = 0;
    for (int i = 0; i < 60 * 60 * 25 && G.scene != HH_LOST && G.scene != HH_DAWN; i++) {
        hh_tick();
        if (G.crowd > peak) peak = G.crowd;
        if (G.lit > last) { last = G.lit; if (last == 12) twelve = secs(); }
        if (G.boss && !boss) boss = secs();
        if (i % 30 == 0) ok &= sane();
    }
    if (loud) {
        printf("seed %2u %-12s %-4s %2d:%02d lit %2d (all at %3d, boss at %3d) level %2d kills %4d peak %3d caught %d hp %d build", seed, HERO[hero].name, G.scene == HH_DAWN ? "WON" : G.scene == HH_LOST ? "lost" : "STUCK", secs() / 60, secs() % 60, G.lit, twelve, boss, G.level, G.kills, peak, G.nfam, G.hp);
        for (int i = 0; i < I_N; i++) if (G.lv[i]) printf(" %.4s%d", ITEM[i].name, G.lv[i]);
        printf("\n");
    }
    *top = peak;
    return ok ? G.scene : -1;
}
int main(int c, char **v) {
    int nights = c > 1 ? atoi(v[1]) : 10, first = c > 2 ? atoi(v[2]) : 1, won = 0, lost = 0, bad = 0, most = 0, top;
    long ticks = 0;
    clock_t t0 = clock();
    for (int i = 0; i < nights; i++) {
        int r = run((u32)(first + i), i % NHERO, 1, &top);
        ticks += G.tick; won += r == HH_DAWN; lost += r == HH_LOST; bad += r != HH_DAWN && r != HH_LOST; if (top > most) most = top;
    }
    double s = (double)(clock() - t0) / CLOCKS_PER_SEC;
    printf("%d won, %d lost, %.3f ms a tick\n", won, lost, s * 1000 / ticks);
    want(!bad, "every night ends, and nothing leaves the town");
    want(most > 120, "the crowd gets big");
    want(s * 1000 / ticks < 2, "a tick takes under 2 ms");
    run(77, 0, 0, &top); u32 a = sum_state(); run(77, 0, 0, &top);
    want(a == sum_state(), "the same seed gives the same night");
    u8 kept[64]; int n = hh_save(kept), best = G.best; hh_boot(5); hh_load(kept, n);
    want(best > 0 && G.best == best, "the best night is kept");
    /* The same pictures everywhere: CI compares this line between machines. */
    u32 all = 0;
    hh_boot(9); hh_size(480, 270); hh_bot(1);
    for (int i = 0; i < 60 * 60 * 6; i++) { hh_tick(); if (i % 120 == 0) { hh_frame(); all = all * 31 + hh_hash(); } }
    static short snd[735]; for (int i = 0; i < 900; i++) { hh_tick(); hh_sound(snd, 735, 44100); for (int k = 0; k < 735; k++) all = all * 31 + (u16)snd[k]; }
    t0 = clock(); for (int i = 0; i < 300; i++) { hh_tick(); hh_frame(); }
    s = (double)(clock() - t0) / CLOCKS_PER_SEC * 1000 / 300;
    printf("%.2f ms a frame\n", s); want(s < 8, "a frame takes under 8 ms, half of what there is");
    printf("PICTURE %08x\n", all);
    printf(fails ? "FAILED\n" : "ALL PASS\n");
    return fails != 0;
}
