/* Writes each tune to a wav and says how loud it is. Usage: wav DIR */
#include <stdio.h>
#include "../core/hohohorde.c"
static void w32(FILE *f, u32 v) { fwrite(&v, 4, 1, f); }
int main(int c, char **v) {
    static short b[44100 * 25];
    static const char *const N[4] = {"title", "night", "boss", "dawn"};
    int bad = 0; (void)c;
    for (int t = 0; t < 4; t++) {
        hh_boot(3); zero(&Y, sizeof Y); Y.tune = -1;
        if (t) { begin(0); G.lit = t == 1 ? 8 : 5; G.boss = t == 2; if (t == 3) G.boss_state = B_DEAD; }
        SFX = 0; hh_sound(b, 44100 * 25, 44100);
        char f[300]; snprintf(f, sizeof f, "%s/%s.wav", v[1], N[t]); FILE *o = fopen(f, "wb");
        fwrite("RIFF", 4, 1, o); w32(o, 36 + sizeof b); fwrite("WAVEfmt ", 8, 1, o); w32(o, 16); w32(o, 1 | 1 << 16); w32(o, 44100); w32(o, 88200); w32(o, 2 | 16 << 16); fwrite("data", 4, 1, o); w32(o, sizeof b); fwrite(b, 1, sizeof b, o); fclose(o);
        int peak = 0, clip = 0; double sum = 0;
        for (int i = 0; i < 44100 * 25; i++) { int a = iabs(b[i]); if (a > peak) peak = a; clip += a >= 30000; sum += a; }
        int ok = peak > 4000 && clip < 50; bad += !ok;
        printf("%s %s peak %d mean %.0f clipped %d\n", ok ? "PASS" : "FAIL", N[t], peak, sum / (44100 * 25), clip);
    }
    return bad;
}
