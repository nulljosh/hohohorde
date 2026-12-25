/* The bot plays and raw RGBA frames go to stdout, for ffmpeg. Usage: film seed hero w h from_second seconds fps [x: leave the menus out] */
#include <stdio.h>
#include <stdlib.h>
#include "../core/hohohorde.c"
int main(int c, char **v) {
    if (c < 8) return 1;
    int from = atoi(v[5]) * 60, n = atoi(v[6]) * 60, step = 60 / atoi(v[7]), at = 0;
    hh_boot((u32)atoi(v[1])); hh_size(atoi(v[3]), atoi(v[4])); begin(atoi(v[2])); town_again(); hh_bot(1);
    while (at < from + n && G.scene != HH_LOST && G.scene != HH_DAWN) {
        hh_tick();
        if (at++ >= from && at % step == 0 && (c < 9 || G.scene == HH_PLAY)) fwrite(hh_frame(), 4, (size_t)(G.vw * G.vh), stdout);
    }
    fprintf(stderr, "ended at %d s, %d lit, scene %d\n", at / 60, G.lit, G.scene);
    return 0;
}
