/* Pictures for the App Store, played by the bot: build/store NAME w h top bottom left right SEED writes NAME_1.ppm and so on.
 * iPhone: 220 478 31 17 0 0, six times up. iPad: 295 394 5 3 0 0, seven times up and cut to 2064 by 2752. Seed 9. */
#include <stdio.h>
#include <stdlib.h>
#include "../core/hohohorde.c"
static void save(const char *d, int k) { char f[400]; const u8 *p = hh_frame(); snprintf(f, 400, "%s_%d.ppm", d, k); FILE *o = fopen(f, "wb"); fprintf(o, "P6 %d %d 255\n", G.vw, G.vh); for (int i = 0; i < G.vw * G.vh; i++) fwrite(p + i * 4, 1, 3, o); fclose(o); }
/* 1 a crowd by lit houses, 2 snake, 3 cards, 4 the boss, 5 the reward, 6 morning */
int main(int c, char **v) {
    int got[8] = {0}, best = 0; hh_boot((u32)atoi(v[8])); hh_size(atoi(v[2]), atoi(v[3])); hh_safe(atoi(v[4]), atoi(v[5]), atoi(v[6]), atoi(v[7])); hh_bot(1);
    for (int i = 0; i < 60 * 900 && G.scene != HH_DAWN && G.scene != HH_LOST; i++) {
        hh_tick(); int s = G.scene, near = 0;
        if (s == HH_PLAY && !G.boss && G.lit >= 4 && !G.flash) { for (int h = 0; h < NHOUSE; h++) if (G.h[h].lit && iabs(wdx(G.h[h].x, G.hx)) < 70 * FX && iabs(wdy(G.h[h].y, G.hy)) < 110 * FX) near = 200; int sc = near + G.crowd + G.found * 6; if (near && sc > best && !G.toast_t) { best = sc; save(v[1], 1); } }
        if (s == HH_GAME && G.card_t == 330) { save(v[1], 20 + G.h[G.door].task); }
        if (s == HH_CARDS && G.level > 8 && !got[3] && G.card_t == 22) got[3] = 1, save(v[1], 3);
        if (s == HH_PLAY && G.boss) { if (iabs(wdx(G.e[G.boss - 1].x, G.hx)) < 60 * FX && iabs(wdy(G.e[G.boss - 1].y, G.hy)) < 100 * FX && !G.e[G.boss - 1].flash && G.boss_state != B_DEAD && got[4]++ == 200) save(v[1], 4); }
        if (s == HH_DOOR && G.card_t == 22 && G.lit > 4 && !got[5]) got[5] = 1, save(v[1], 5);
    }
    printf("%s seed %s: %s, lit %d\n", v[1], v[8], G.scene == HH_DAWN ? "won" : "lost", G.lit);
    if (G.scene == HH_DAWN) { for (int i = 0; i < 90; i++) hh_tick(); save(v[1], 6); }
}
