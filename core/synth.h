/* synth.h: the music box. Old carols, all long out of copyright, set for four voices that join as the town lights up. */

static const u32 NOTE[12] = {66976, 70959, 75178, 79649, 84385, 89402, 94719, 100351, 106318, 112640, 119338, 126434};
/* note, length in eighths. 0 rests. */
static const u8 DECK[] = {72,3,70,1,69,2,67,2, 65,2,67,2,69,2,65,2, 67,1,69,1,70,1,67,1,69,3,67,1, 65,2,64,2,65,4, 72,3,70,1,69,2,67,2, 65,2,67,2,69,2,65,2, 67,1,69,1,70,1,67,1,69,3,67,1, 65,2,64,2,65,4,
    67,3,69,1,70,2,67,2, 69,3,70,1,72,2,67,2, 69,1,71,1,72,2,74,1,76,1,77,2, 76,2,74,2,72,4, 72,3,70,1,69,2,67,2, 65,2,67,2,69,2,65,2, 74,1,74,1,74,1,74,1,72,3,70,1, 69,2,67,2,65,4, 0,0};
static const u8 DECK_B[] = {53,53,53,53,48,53,48,53, 53,53,53,53,48,53,48,53, 48,48,53,48,53,50,55,48, 53,53,53,53,58,53,48,53};
static const u8 REST_YE[] = {64,2,71,2,71,2,69,2, 67,2,66,2,64,2,62,2, 64,2,66,2,67,2,69,2, 71,6,64,2, 64,2,71,2,71,2,69,2, 67,2,66,2,64,2,62,2, 64,2,66,2,67,2,69,2, 71,6,71,2,
    72,2,69,2,71,2,72,2, 74,2,76,2,71,2,69,2, 67,2,64,2,66,2,67,2, 69,4,67,2,69,2, 71,4,72,2,71,2, 71,2,69,2,67,2,66,2, 64,4,67,1,66,1,64,2, 69,4,67,2,69,2, 71,2,72,2,74,2,76,2, 71,2,69,2,67,2,66,2, 64,8, 0,8, 0,0};
static const u8 REST_YE_B[] = {52|128,52|128,48,50, 48,45|128,47,47, 52|128,52|128,48,50, 48,45|128,47,47, 45|128,45|128,43,43, 52|128,47|128,50,50, 43,45|128,47,47, 52|128,52|128,50,50, 43,45|128,47,47, 52|128,52|128,52|128,52|128};
static const u8 BELLS[] = {70,2,69,1,70,1,67,2, 70,2,69,1,70,1,67,2, 70,2,69,1,70,1,67,2, 70,2,69,1,70,1,67,2, 74,2,72,1,74,1,70,2, 74,2,72,1,74,1,70,2, 74,2,72,1,74,1,70,2, 74,2,72,1,74,1,70,2,
    79,2,79,1,77,1,75,1,74,1, 72,2,72,1,74,1,75,1,74,1, 72,2,70,1,72,1,67,2, 70,2,69,1,70,1,67,2, 62,1,64,1,66,1,67,1,69,1,70,1, 72,2,70,2,69,2, 70,2,69,1,70,1,67,2, 70,2,69,1,70,1,67,2, 0,0};
static const u8 BELLS_B[] = {55|128,53|128,51,50|128, 55|128,53|128,51,50|128, 48|128,48|128,51,55|128, 50,50,55|128,55|128};
static const u8 JOY[] = {74,4,73,3,71,1, 69,6,67,2, 66,4,64,4, 62,6,69,2, 71,6,71,2, 73,6,73,2, 74,6,74,2, 74,2,73,2,71,2,69,2, 69,3,67,1,66,2,74,2, 74,2,73,2,71,2,69,2, 69,3,67,1,66,2,66,2, 66,2,66,2,66,2,66,1,67,1, 69,6,67,1,66,1, 64,2,64,2,64,2,64,1,66,1, 67,6,66,1,64,1, 62,2,74,4,71,2, 69,3,67,1,66,2,67,2, 66,4,64,4, 62,8, 0,8, 0,0};
static const u8 JOY_B[] = {50,45,50,43,45,45,50,50, 43,43,45,45,50,50,50,43, 50,50,50,43,50,50,50,50, 50,50,45,45,45,45,50,43, 50,50,45,45,50,50,50,50};
struct tune { const u8 *n, *b; u8 bars, step, bpm; };       /* step: eighths under each bass note */
static const struct tune TUNE[4] = {{DECK, DECK_B, 32, 4, 150}, {REST_YE, REST_YE_B, 40, 4, 132}, {BELLS, BELLS_B, 16, 6, 176}, {JOY, JOY_B, 40, 4, 126}};

struct voice { u32 ph, inc; int slide, vol, fall, wait; u8 wave; };
static struct { int tune, at, left, eighth, unit, seed, chime, quiet; struct voice v[14]; int next, gap[Z_N]; } Y HH_DATA;
enum { V_BOX, V_SOFT, V_PULSE, V_NOISE, V_BELL };

static u32 pitch(int midi, int rate) { return ((NOTE[midi % 12] >> imax(0, 9 - midi / 12)) << 14) / (u32)rate << 14; }
static void play(int slot, u32 inc, int slide, int vol, int ms, int wave, int wait, int rate) {
    struct voice *v = &Y.v[slot < 0 ? 5 + Y.next++ % 9 : slot];
    v->ph = 0; v->inc = inc; v->slide = slide; v->vol = vol << 12; v->fall = (vol << 12) / imax(1, ms * (rate / 100) / 10); v->wave = (u8)wave; v->wait = wait * (rate / 100) / 10;
}
static void effects(int rate) {
    u32 s = SFX; SFX = 0; Y.quiet++;
    for (int z = 0; z < Z_N; z++) { if (Y.gap[z]) Y.gap[z]--; if (!(s >> z & 1) || Y.gap[z]) continue; Y.gap[z] = z < 3 ? 2 : 1;
        #define P(m) pitch(m, rate)
        static const u8 UP[14] = {72, 74, 76, 79, 81, 84, 86, 88, 91, 93, 96, 98, 100, 103};      /* one after another climbs */
        switch (z) {
        case Z_HIT: play(-1, P(50), -(int)(P(50) / 3000), 260, 40, V_NOISE, 0, rate); break;
        case Z_KILL: play(-1, P(62), -(int)(P(62) / 4000), 420, 70, V_SOFT, 0, rate); break;
        case Z_GEM: if (Y.quiet > 42) Y.chime = 0; Y.quiet = 0; play(-1, P(UP[imin(13, Y.chime++)]), 0, 420, 130, V_BOX, 0, rate); break;
        case Z_LEVEL: for (int i = 0; i < 4; i++) play(-1, P(72 + i * 4 + (i > 1) * -1 + (i > 2) * 2), 0, 1000, 420, V_BELL, i * 70, rate); break;
        case Z_HURT: play(-1, P(45), -(int)(P(45) / 6000), 1500, 170, V_PULSE, 0, rate); play(-1, P(60), 0, 900, 90, V_NOISE, 0, rate); break;
        case Z_LIT: for (int i = 0; i < 5; i++) { static const u8 C[5] = {60, 67, 72, 76, 84}; play(-1, P(C[i]), 0, 1200, 900, V_BELL, i * 55, rate); } break;
        case Z_BELL: play(-1, P(79), 0, 1100, 700, V_BELL, 0, rate); break;
        case Z_THROW: play(-1, P(70), (int)(P(70) / 9000), 160, 60, V_NOISE, 0, rate); break;
        case Z_BOOM: play(-1, P(36), -(int)(P(36) / 9000), 1500, 260, V_NOISE, 0, rate); play(-1, P(40), -(int)(P(40) / 9000), 1500, 200, V_SOFT, 0, rate); break;
        case Z_PICK: play(-1, P(76), 0, 900, 120, V_BOX, 0, rate); play(-1, P(83), 0, 900, 260, V_BOX, 70, rate); break;
        case Z_BOSS: for (int i = 0; i < 3; i++) play(-1, P(43 - i), 0, 1700, 900, V_PULSE, i * 260, rate); break;
        case Z_STEAM: for (int i = 0; i < 4; i++) { static const u8 C[4] = {76, 72, 74, 67}; play(-1, P(C[i]), 0, 1000, 520, V_SOFT, i * 210, rate); } play(-1, P(90), 0, 500, 900, V_NOISE, 0, rate); break;
        case Z_LOST: for (int i = 0; i < 4; i++) { static const u8 C[4] = {67, 63, 60, 55}; play(-1, P(C[i]), 0, 1300, 700, V_BOX, i * 230, rate); } break;
        case Z_WIN: for (int i = 0; i < 6; i++) { static const u8 C[6] = {60, 64, 67, 72, 76, 84}; play(-1, P(C[i]), 0, 1300, 1300, V_BELL, i * 90, rate); } break;
        case Z_SNUFF: play(-1, P(67), -(int)(P(67) / 26000), 1500, 600, V_PULSE, 0, rate); play(-1, P(80), 0, 900, 500, V_NOISE, 0, rate); break;
        case Z_UI: play(-1, P(84), 0, 600, 60, V_BOX, 0, rate); break;
        case Z_SLED: for (int i = 0; i < 6; i++) play(-1, P(96 + (i & 1) * 3), 0, 700, 150, V_BELL, i * 90, rate); break;
        }
    }
}
static int LOCK HH_DATA;                       /* films hold one tune through every cut: its number plus one */
static void next_eighth(int rate) {
    int want = G.scene == HH_TITLE || G.scene == HH_PICK ? 0 : G.boss_state == B_DEAD ? 3 : G.boss ? 2 : 1, joined = want == 1 ? G.lit : 12;
    if (LOCK) { want = LOCK - 1; joined = 12; }
    if (want != Y.tune) { Y.tune = want; Y.at = Y.left = Y.eighth = 0; }
    const struct tune *t = &TUNE[Y.tune];
    Y.unit = rate * 30 / t->bpm;
    if (!Y.left) {
        if (!t->n[Y.at + 1]) { Y.at = 0; Y.eighth = 0; }
        int n = t->n[Y.at], l = t->n[Y.at + 1];
        if (n) play(0, pitch(n + (Y.tune == 1 ? 0 : 0), rate), 0, 1500, 260 + l * 190, V_BOX, 0, rate);
        if (n && joined > 7) play(4, pitch(n + 12, rate), 0, 420, 200 + l * 120, V_BELL, 0, rate);
        Y.left = l; Y.at += 2;
    }
    Y.left--;
    int b = t->b[Y.eighth / t->step % t->bars], in = Y.eighth % t->step, root = b & 127, minor = b >> 7;
    if (in == 0 || (in == t->step / 2 && joined > 5)) play(1, pitch(root - (in ? 5 : 12) + (in ? 12 : 12), rate), 0, 1500, 420, V_SOFT, 0, rate);
    if (joined > 1) { static const u8 ARP[6] = {0, 2, 1, 2, 0, 1}; int k = ARP[in % 6]; play(2, pitch(root + 12 + (k == 0 ? 0 : k == 1 ? 4 - minor : 7), rate), 0, 360, 200, V_PULSE, 0, rate); }
    if (joined > 3) play(3, 0, 0, Y.eighth & 1 ? 230 : 420, Y.eighth & 1 ? 40 : 80, V_NOISE, 0, rate);      /* sleigh bells */
    Y.eighth++;
}
void hh_sound(short *out, int n, int rate) {
    static int left HH_DATA, tick HH_DATA; static u32 noise HH_DATA;
    if (!noise) noise = 1;
    for (int i = 0; i < n; i++) {
        int sum = 0;
        if (--tick <= 0) { tick = rate / 60; effects(rate); }
        if (--left <= 0) { next_eighth(rate); left = Y.unit; }
        noise ^= noise << 13; noise ^= noise >> 17; noise ^= noise << 5;
        for (int k = 0; k < 14; k++) {
            struct voice *v = &Y.v[k];
            int s, vol;
            if (v->wait) { v->wait--; continue; }
            if (v->vol <= 0) continue;
            vol = v->vol >> 12; v->ph += v->inc; v->inc += (u32)v->slide;
            if ((int)v->inc < 0) v->inc = 0;
            int a = (int)(v->ph >> 24);
            switch (v->wave) {
            case V_BOX: s = isin(a) + isin(a * 4) * (vol >> 5) / 160; break;
            case V_SOFT: s = (a < 128 ? a : 255 - a) * 64 - 4096; break;
            case V_PULSE: s = a < 72 ? 2600 : -1000; break;
            case V_BELL: s = isin(a) * 3 / 4 + isin(a * 3) / 5 + isin(a * 5) / 7; break;
            default: s = (int)(noise & 8191) - 4096; break;
            }
            sum += s * vol / 1024;
            v->vol -= k < 5 || v->wave == V_BELL || v->wave == V_BOX ? imax(1, (int)(((u32)v->vol >> 11) * (u32)v->fall / (u32)imax(1, 2000))) / 2 + v->fall / 3 : v->fall;
        }
        out[i] = (short)(G.sound_off ? 0 : iclamp(sum, -30000, 30000));
    }
}
