/* One moment of a real night with nothing written over it, at any size: build/steam TICK W H RIGHT DOWN OUT.ppm (RIGHT and DOWN move the hero from the middle). */
#include <stdio.h>
#include <stdlib.h>
#define HH_MAXW 960
#define HH_MAXH 480
#include "../core/hohohorde.c"
#ifdef SHOTS
/* build/steam_shots N OUT.ppm: the Nth picture for the store page. */
int main(int n, char **v) {
    static const struct { int scene, lit, wait; } WANT[] = {{HH_PLAY, 4, 900}, {HH_GAME, 3, 420}, {HH_PLAY, 5, 1200}, {HH_GAME, 5, 420}, {HH_CARDS, 4, 25}, {HH_GAME, 2, 420}};
    if (n < 3) return 1;
    int k = atoi(v[1]) - 1, t = 0;
    hh_boot(9); hh_size(480, 270); hh_bot(1);
    for (int i = 0; i < 60 * 900 && t < WANT[k].wait; i++) { hh_tick(); if (hh_look(HH_LIT) == WANT[k].lit && hh_look(HH_SCENE) == WANT[k].scene) t++; else if (WANT[k].scene != HH_PLAY) t = 0; }
    const unsigned char *p = hh_frame(); FILE *f = fopen(v[2], "wb"); if (!f) return 1;
    fprintf(f, "P6\n480 270\n255\n"); for (int i = 0; i < 480 * 270; i++) fwrite(p + i * 4, 1, 3, f);
    return fclose(f);
}
#else
int main(int n, char **v) {
    if (n < 7) return 1;
    int w = atoi(v[2]), h = atoi(v[3]);
    hh_boot(9); hh_size(480, 300); hh_bot(1);
    for (int i = 0; i <= atoi(v[1]); i++) hh_tick();
    G.camx -= atoi(v[4]) * FX; G.camy -= atoi(v[5]) * FX; G.vw = w; G.vh = h; G.shake = 0;
    for (int i = 0; i < MAXPOP; i++) G.pops[i].on = 0;   /* Valve allows no writing on these but the name */
    G.camx &= WWF - 1; G.camy &= WHF - 1;
    if (!town_made) lay_town();
    palette(); lights(); ground(); world(); in_the_air(); weather();
    FILE *f = fopen(v[6], "wb"); if (!f) return 1;
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (int i = 0; i < w * h; i++) { u32 c = LUT[PIX[i]]; fwrite(&c, 1, 3, f); }
    return fclose(f);
}
#endif
