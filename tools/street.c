/* The page's footer: one whole street with all twelve houses on it, cold and then warm, and the walkers. build/street DIR; tools/street.py makes site/street.png and site/walkers.png. */
#include <stdio.h>
#define HH_MAXW 2048
#define HH_MAXH 160
#define HH_BARE 1
#include "../core/hohohorde.c"
static void put(const char *d, const char *n, int alpha) {
    char f[300]; snprintf(f, sizeof f, "%s/%s.rgba", d, n); FILE *o = fopen(f, "wb");
    for (int i = 0; i < G.vw * G.vh; i++) { u32 c = LUT[PIX[i]]; if (alpha && !PIX[i]) c = 0; fwrite(&c, 1, 4, o); }
    fclose(o); printf("%s %d %d\n", n, G.vw, G.vh);
}
int main(int n, char **v) {
    if (n < 2) return 1;
    hh_boot(9); hh_size(2048, 150);
    for (int i = 0; i < NHOUSE; i++) { G.h[i].x = (85 + i * 170) * FX; G.h[i].y = (ROADY[0] - 22) * FX; }
    lay_town(); G.scene = HH_PLAY; G.hx = 1024 * FX; G.hy = 700 * FX;       /* on the title every house is lit; the hero waits out of sight */
    G.camx = 1024 * FX; G.camy = (ROADY[0] - 20) * FX;
    for (int warm = 0; warm < 2; warm++) {
        for (int i = 0; i < NHOUSE; i++) G.h[i].lit = (u8)warm;
        palette(); lights(); for (int i = 0; i < G.vw * G.vh; i++) LIT[i] = warm ? 255 : 0;
        ground(); world(); put(v[1], warm ? "warm" : "cold", 0);
    }
    G.vw = 19 * 28; G.vh = 34; for (int i = 0; i < G.vw * G.vh; i++) PIX[i] = 0;
    for (int f = 0; f < 2; f++) feet(S_lamplighter, 1 + f, 14 + f * 28, 32, 0, D_RAW, 0);
    for (int p = 0; p < NPAL; p++) for (int f = 0; f < 2; f++) feet(PALS[p], f, 14 + (2 + p * 2 + f) * 28, 32, 0, D_WARM, 0);
    mid(S_note, 0, 14 + 18 * 28, 17, D_RAW, 0); put(v[1], "walkers", 1);
    return 0;
}
