/* Plays with the bot and writes pictures. Usage: shot DIR seed hero w h second [second ...]. 0 is the title, -1 the hero screen. */
#include <stdio.h>
#include <stdlib.h>
#include "../core/hohohorde.c"
static void save(const char *dir, const char *n) {
    char f[400]; const u8 *p = hh_frame();
    snprintf(f, sizeof f, "%s/%s.ppm", dir, n); FILE *o = fopen(f, "wb");
    fprintf(o, "P6 %d %d 255\n", G.vw, G.vh); for (int i = 0; i < G.vw * G.vh; i++) fwrite(p + i * 4, 1, 3, o);
    fclose(o);
}
int main(int c, char **v) {
    char n[40]; int hero = atoi(v[3]);
    hh_boot((u32)atoi(v[2])); hh_size(atoi(v[4]), atoi(v[5]));
    int started = 0, card = 0, door = 0;
    for (int i = 6; i < c; i++) {
        int s = atoi(v[i]);
        if (s == 0) { for (int k = 0; k < 420; k++) hh_tick(); save(v[1], "title"); continue; }
        if (s == -1) { G.scene = HH_PICK; for (int k = 0; k < 40; k++) hh_tick(); save(v[1], "pick"); continue; }
        if (!started) { begin(hero); town_again(); hh_bot(1); started = 1; }
        while (secs() < s && G.scene != HH_LOST && G.scene != HH_DAWN) {
            hh_tick();
            if (G.scene == HH_CARDS && G.card_t == 30 && ++card == 4) save(v[1], "cards");
            if (G.scene == HH_DOOR && G.card_t == 30 && ++door == 1) save(v[1], "door");
        }
        if (G.scene == HH_LOST || G.scene == HH_DAWN) { for (int k = 0; k < 97; k++) hh_tick(); save(v[1], "end"); break; }
        snprintf(n, sizeof n, "t%03d", s); save(v[1], n);
    }
    return 0;
}
