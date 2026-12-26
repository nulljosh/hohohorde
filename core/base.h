/* base.h: types, sums without floats, and everything the game remembers, in one struct. */

#ifndef HH_DATA
#define HH_DATA
#endif
#ifndef HH_MAXW
#define HH_MAXW 640
#define HH_MAXH 480
#endif

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

#define FX 256                 /* positions are 256ths of an art pixel */
#define WW 2048                /* the town, in art pixels. It wraps both ways, like Toroid's board */
#define WH 1024
#define WWF (WW * FX)
#define WHF (WH * FX)
#define HZ 60
#define PXS(v) ((v) * FX / HZ) /* pixels a second, as 256ths a tick */

#define MAXE 300
#define MAXS 160
#define MAXG 360
#define MAXP 220
#define MAXPOP 40
#define MAXB 8
#define MAXF 10
#define MAXR 12
#define MAXPROP 230
#define NHOUSE 12
#define NPAL 8
#define TRAIL 128
#define CELL 32
#define GW (WW / CELL)
#define GH (WH / CELL)
#define FROST 8
#define FW (WW / FROST)
#define FH (WH / FROST)
#define MIDNIGHT (9 * 60 * HZ)

enum { I_SNOWBALL, I_HOLLY, I_HEARTH, I_SPARKLER, I_CANE, I_CHESTNUT, I_BELL, I_STAFF, I_WEAPONS,
       I_MITTENS = I_WEAPONS, I_COCOA, I_BOOTS, I_SCARF, I_MISTLETOE, I_TINSEL, I_COAT, I_STOCKING, I_N };
enum { K_FLURRY, K_SNOWLING, K_COAL, K_GINGER, K_PUDDING, K_NUT, K_DRIFT, K_FRUITCAKE, K_WREATH, K_SNUFFER, K_N };
enum { P_SPARK, P_STAR, P_COMET, P_COCOA, P_MISTLETOE, P_CRACKER, P_GIFT, P_SLED, P_BAUBLE, P_PRESENT, P_BELL };
enum { M_BRICKS, M_SNAKE, M_TOROID, M_HAMURAPI, M_JOSHEMON, M_MIRAGE, M_RINGTAILS, M_VICE, M_KEYRATE, M_CODA, M_PATOIS, M_GASTOWN };      /* the game behind each door */
enum { E_FEAST, E_MIGHT, E_HASTE, E_SPEED, E_GUARD, E_REACH, E_LEARN, E_REVIVE, E_LAMPS, E_WARM, E_PALS, E_CHOIR, E_SLEDS, E_SHUTTER, E_COCOA, E_N };
enum { Z_HIT, Z_KILL, Z_GEM, Z_LEVEL, Z_HURT, Z_LIT, Z_BELL, Z_THROW, Z_BOOM, Z_PICK, Z_BOSS, Z_STEAM, Z_LOST, Z_WIN, Z_SNUFF, Z_UI, Z_SLED, Z_N };
enum { SH_SNOW, SH_FIRE, SH_GLOW, SH_NOTE, SH_ZAP };
enum { B_IN, B_WALK, B_SNUFF, B_FROST, B_WARN, B_CHARGE, B_CALL, B_DEAD };

struct enemy { int x, y, kx, ky, hp, dx, dy; short flash, bite, daze, cd, cd2, t; u8 kind, on, face, big; };
struct shot { int x, y, vx, vy; short dmg, life, last; u8 kind, pierce, on, spin; };
struct gem { int x, y; short worth, t; u8 kind, on, pull, slot; };
struct part { int x, y, vx, vy; u8 life, max, col, kind; };
struct pop { int x, y; short n, t; u8 col, on; };
struct cane { int x, y, vx, vy; short t, dmg; u8 on, back; };
struct nut { int x, y, sx, sy; short t, r, dmg; u8 on; };
struct ring { int x, y; short r, max, dmg; u8 col, on, thick, kind; };
struct house { int x, y; short prog, cd, glow, t; u8 art, lit, task, on, snuffed, tries, hard; };
struct mini { int id, state, won, clock, t, total, n, need, hp, was, last, sel, show, ans, used, oops, yes, x, y, bx, by, vx, vy, a, b, c, dir, next, len; short opt[3], list[40]; u8 board[160]; };
struct pal { int x, y; short cd; u8 kind, found, face, order; };
struct prop { short x, y; u8 kind, owner; };

static struct game {
    int scene, tick, t, bot, dirty, by_touch;
    u32 seed, held, was, pressed;
    int stick_x, stick_y, touch_x, touch_y, touch_on, touch_was, touch_ox, touch_oy, tap, tap_x, tap_y;
    int vw, vh, it, ib, il, ir;             /* the picture, and what a notch or a home bar covers of it */
    /* the one you play */
    int hx, hy, hvx, hvy, aim, hero, hp, maxhp, hurt, walk, flip, sled, safe, revive;
    int level, xp, pending, kills, glow_got;
    u8 lv[I_N];
    int cd[I_WEAPONS], spin, sweep, sweep_a;
    /* everyone else */
    struct enemy e[MAXE];
    short cell[GW * GH], next[MAXE];
    int crowd;
    struct shot s[MAXS];
    struct gem g[MAXG];
    struct part p[MAXP];
    struct pop pops[MAXPOP];
    struct cane c[MAXB];
    struct nut f[MAXF];
    struct ring r[MAXR];
    struct house h[NHOUSE];
    struct pal pals[NPAL];
    int lit, doing, found, order;
    int trail[TRAIL][2], trail_at;
    int fam[3], nfam, fam_a, fam_cd[3];
    /* the night */
    int spawn_cd, flock_cd, pickup_cd, sled_cd, elites, calm;
    int boss, boss_state, boss_t, boss_max, boss_goal, boss_vx, boss_vy, boss_plan, late;
    u8 frost[FH][FW];
    int frost_cd, frost_n, chill;
    struct mini m; int lit_at;
    /* choices */
    u8 offer[3];
    int offers, sel, door, card_t;
    u8 perk[E_N];
    /* how it feels */
    int camx, camy, shake, hold, slow, flash, dark;
    char toast[44], task[44], street[20];
    int toast_t, street_t, street_id, hint;
    int fade, end_t, pop_at, bot_way, stood, npop;
    /* kept between nights */
    int best, wins, nights, sound_off, seen;
} G HH_DATA;

static u32 SFX HH_DATA;      /* sounds asked for since the synth last looked, one bit each */
static void sfx(int z) { SFX |= 1u << z; }

static const short SINQ[65] = {0,101,201,301,401,501,601,700,799,897,995,1092,1189,1285,1380,1474,1567,1660,1751,1842,1931,2019,2106,2191,2276,2359,2440,2520,2598,2675,2751,2824,2896,2967,3035,3102,3166,3229,3290,3349,3406,3461,3513,3564,3612,3659,3703,3745,3784,3822,3857,3889,3920,3948,3973,3996,4017,4036,4052,4065,4076,4085,4091,4095,4096};
static const u8 ATAN[33] = {0,1,3,4,5,6,8,9,10,11,12,13,15,16,17,18,19,20,21,22,23,24,25,25,26,27,28,29,29,30,31,31,32};

/* A circle is 256 steps. 0 is east, 64 is south. Results are out of 4096. */
static int isin(int a) {
    int q = a & 63;
    switch ((a >> 6) & 3) {
    case 0: return SINQ[q];
    case 1: return SINQ[64 - q];
    case 2: return -SINQ[q];
    default: return -SINQ[64 - q];
    }
}
static int icos(int a) { return isin(a + 64); }
static int iabs(int v) { return v < 0 ? -v : v; }
static int imin(int a, int b) { return a < b ? a : b; }
static int imax(int a, int b) { return a > b ? a : b; }
static int iclamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static u32 isqrt(u32 v) {
    u32 r = 0, b = 1u << 30;
    while (b > v) b >>= 2;
    while (b) {
        if (v >= r + b) { v -= r + b; r = (r >> 1) + b; }
        else r >>= 1;
        b >>= 2;
    }
    return r;
}
static int iatan2(int y, int x) {
    int ax = iabs(x), ay = iabs(y), a;
    if (!ax && !ay) return 0;
    while (ax > 60000 || ay > 60000) { ax >>= 1; ay >>= 1; }
    a = ax >= ay ? ATAN[ay * 32 / ax] : 64 - ATAN[ax * 32 / ay];
    if (x < 0) a = 128 - a;
    if (y < 0) a = 256 - a;
    return a & 255;
}
/* The short way from b to a round the town. */
static int wdx(int a, int b) { int d = (a - b) & (WWF - 1); return d >= WWF / 2 ? d - WWF : d; }
static int wdy(int a, int b) { int d = (a - b) & (WHF - 1); return d >= WHF / 2 ? d - WHF : d; }
static int far(int ax, int ay, int bx, int by) {   /* art pixels apart */
    int x = wdx(ax, bx) / FX, y = wdy(ay, by) / FX;
    return (int)isqrt((u32)(x * x + y * y));
}
static u32 rnd(void) { G.seed ^= G.seed << 13; G.seed ^= G.seed >> 17; G.seed ^= G.seed << 5; return G.seed; }
static int rnd_n(int n) { return n > 0 ? (int)(rnd() % (u32)n) : 0; }
static u32 hash2(int x, int y) { u32 h = (u32)x * 374761393u + (u32)y * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static void zero(void *p, u32 n) { volatile u8 *b = (volatile u8 *)p; while (n--) *b++ = 0; }
static int put_str(char *d, int at, int cap, const char *s) { while (*s && at < cap - 1) d[at++] = *s++; d[at] = 0; return at; }
static int put_num(char *d, int at, int cap, int v) {
    char t[12]; int n = 0;
    if (v < 0) { if (at < cap - 1) d[at++] = '-'; v = -v; }
    do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (n && at < cap - 1) d[at++] = t[--n];
    d[at] = 0;
    return at;
}
static void say(const char *s) { put_str(G.toast, 0, (int)sizeof G.toast, s); G.toast_t = 210; }
