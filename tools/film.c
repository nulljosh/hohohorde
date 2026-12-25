/* Films the real game with no window. The bot plays a seed once to find a moment, then again to record it.
 *   film gif SEED HERO W H FROM SECONDS FPS [x]   raw RGBA to stdout; x leaves the menus out
 *   film scan HERO FIRST LAST                     what happens in each seed, and when
 *   film night SEED HERO OUT                      one whole night
 *   film list FILE OUT TUNE                       the shots in FILE, one a line (0 lets the music follow the game):
 *     seed hero event n offset length flags|caption / caption|voice.raw   times in ticks; flags f = face, d = duck
 * OUT gets OUT.raw.wav for the sound and goes through ffmpeg for the picture. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../core/hohohorde.c"
#define W 480
#define H 270
#define RATE 44100
enum { E_START, E_LIT, E_ELITE, E_CAUGHT, E_SLED, E_BEST, E_BOSS, E_SNUFF, E_ICE, E_WON, E_LOST, E_SECOND, E_CARDS, E_DOOR, E_TITLE, E_PICK, E_GAME, E_ALL = E_GAME + NHOUSE };
static const char *const EV[E_ALL] = {"start", "lit", "elite", "caught", "sled", "best", "boss", "snuff", "ice", "won", "lost", "second", "cards", "door", "title", "pick",
    "bricks", "snake", "toroid", "hamurapi", "joshemon", "mirage", "ringtails", "vice", "keyrate", "coda", "patois", "gastown"};
static int seen[E_ALL], prev[E_ALL];
static FILE *pic, *snd; static long samples;

static int best_count(void) { int n = 0; for (int i = 0; i < I_WEAPONS; i++) n += G.lv[i] > 5; return n; }
static void start(u32 seed, int hero) { hh_boot(seed); hh_size(W, H); begin(hero); town_again(); hh_bot(1); memset(seen, 0, sizeof seen); memset(prev, 0, sizeof prev); SFX = 0; }
static void watch(void) {       /* counts things as they happen */
    int now[E_ALL] = {0};
    now[E_LIT] = G.lit; now[E_ELITE] = G.elites; now[E_CAUGHT] = G.nfam; now[E_SLED] = G.sled > 0; now[E_BEST] = best_count(); now[E_BOSS] = G.boss > 0;
    now[E_SNUFF] = G.boss && G.boss_state == B_SNUFF; now[E_ICE] = G.frost_n > 30; now[E_WON] = G.boss_state == B_DEAD; now[E_LOST] = G.end_t && G.boss_state != B_DEAD;
    now[E_CARDS] = G.scene == HH_CARDS; now[E_DOOR] = G.scene == HH_DOOR; if (G.scene == HH_GAME) now[E_GAME + G.m.id] = 1;
    for (int i = 0; i < E_ALL; i++) { if (now[i] > prev[i]) seen[i]++; prev[i] = now[i]; }
    seen[E_SECOND] = secs(); seen[E_START] = 1;
}
static int over_now(void) { return G.scene == HH_LOST || G.scene == HH_DAWN; }

/* --- Drawing on top of the finished picture --- */
static u32 rgb(int c) { u32 v = HH_PAL[c]; return 0xff000000u | (v & 255) << 16 | (v & 0xff00) | v >> 16; }
static void px(int x, int y, u32 c) { if (x >= 0 && y >= 0 && x < W && y < H) OUT[y * W + x] = c; }
static void big(int x, int y, const char *s, int c, int k) {
    for (; *s; s++) { const u8 *g = HH_FONT[(*s - 32) & 63]; for (int b = 0; b < 7 * k; b++) for (int a = 0; a < g[0] * k; a++) if (g[1 + b / k] >> (a / k) & 1) px(x + a, y + b, rgb(c)); x += (g[0] + 1) * k; }
}
static void caption(const char *s, int y, int c, int room) {
    int k = wide(s) * 2 > room - 12 ? 1 : 2, x = (room - wide(s) * k) / 2;
    for (int b = -2; b < 4; b++) for (int a = -2; a < 3; a++) if (a || b) big(x + a, y + b, s, C_k, k);
    big(x, y, s, c, k);
}
static void face(int loud, int t) {
    int k = 4, w = 18 * k + 8, h = 15 * k + 6, ox = W - w - 8, oy = H - h - 8, f = HH_FIRST[HERO[G.hero].art] + 1, bob = loud > 2500 ? (t / 5 & 1) : 0;
    for (int b = -1; b < h + 1; b++) for (int a = -1; a < w + 1; a++) {
        int in = a >= 3 && b >= 3 && a < w - 3 && b < h - 3;
        px(ox + a, oy + b, rgb(a < 0 || b < 0 || a >= w || b >= h ? C_k : in ? (b > h - 14 ? C_b : C_d) : ((a + b + t / 6) & 7) < 4 ? C_r : C_i));
    }
    const u8 *p = HH_PIX + HH_FRAME[f].off; int fw = HH_FRAME[f].w;
    int blink = t % 190 < 7 || (t % 190 > 100 && t % 380 < 107);
    for (int b = 0; b < 14 * k; b++) for (int a = 0; a < fw * k; a++) {
        int sx_ = a / k, sy_ = b / k, c = p[sy_ * fw + sx_], y = oy + 5 + b + bob;
        if (G.hero == 0) {
            if (blink && sy_ == 8 && (sx_ == 6 || sx_ == 10)) c = C_p;
            int open = loud > 6500 ? 2 : loud > 1800 ? 1 : 0;       /* the mouth follows the voice */
            if (sy_ == 10 && sx_ >= 7 && sx_ <= 9) { int m = b - 10 * k; c = !open ? (m == 1 && sx_ == 8 ? C_h : C_p) : (sx_ == 8 || open == 2) && m < 1 + open ? (m == open ? C_r : C_w) : C_p; }
        }
        if (c && y < oy + h - 3) px(ox + 4 + a, y, rgb(c));
    }
}

static void open_out(const char *out) {
    char cmd[700];
    snprintf(cmd, sizeof cmd, "ffmpeg -v error -y -f rawvideo -pix_fmt rgba -s %dx%d -r 60 -i - -vf scale=1920:1080:flags=neighbor -threads 2 -c:v libx264 -preset veryfast -crf 17 -tune animation -pix_fmt yuv420p '%s.video.mp4'", W, H, out);
    pic = popen(cmd, "w"); snprintf(cmd, sizeof cmd, "%s.raw", out); snd = fopen(cmd, "wb");
}
static void one_frame(const short *voice, int duck, int fade) {
    short b[735];
    if (fade < 256) for (int i = 0; i < W * H; i++) { u32 v = OUT[i]; OUT[i] = 0xff000000u | ((v >> 16 & 255) * (u32)fade >> 8) << 16 | ((v >> 8 & 255) * (u32)fade >> 8) << 8 | ((v & 255) * (u32)fade >> 8); }
    fwrite(OUT, 4, W * H, pic); hh_sound(b, 735, RATE);
    for (int i = 0; i < 735; i++) b[i] = (short)iclamp((duck ? b[i] * 2 / 7 : b[i]) * fade / 256 + (voice ? voice[i] : 0), -32000, 32000);
    fwrite(b, 2, 735, snd); samples += 735;
}
static void shot(char *line) {
    char ev[20], flags[20]; int seed, hero, n, off, len, e, at = 0, target = -1;
    static short voice[RATE * 40]; int vn = 0;
    char *cap = strchr(line, '|'), *vf = cap ? strchr(cap + 1, '|') : 0;
    if (cap) *cap++ = 0;
    if (vf) { *vf++ = 0; vf[strcspn(vf, "\r\n")] = 0; if (*vf) { FILE *f = fopen(vf, "rb"); if (f) { vn = (int)fread(voice, 2, RATE * 40, f); fclose(f); } else fprintf(stderr, "no voice %s\n", vf); } }
    if (cap) cap[strcspn(cap, "\r\n")] = 0;
    if (sscanf(line, "%d %d %19s %d %d %d %19s", &seed, &hero, ev, &n, &off, &len, flags) != 7) return;
    for (e = 0; e < E_ALL && strcmp(ev, EV[e]); e++) {}
    char *caps[12]; int nc = 0, total = 0;
    if (cap && *cap) for (char *p = strtok(cap, "/"); p && nc < 12; p = strtok(0, "/")) { while (*p == ' ') p++; int l = (int)strlen(p); while (l && p[l - 1] == ' ') p[--l] = 0; caps[nc++] = p; total += l + 4; }
    int still = e == E_CARDS || e == E_DOOR;
    if (e == E_TITLE || e == E_PICK) { hh_boot((u32)seed); hh_size(W, H); for (int i = 0; i < off; i++) hh_tick(); if (e == E_PICK) { G.scene = HH_PICK; G.sel = hero; } SFX = 0; }
    else {
        start((u32)seed, hero);
        for (int i = 0; i < 60 * 1500 && target < 0 && !over_now(); i++) { hh_tick(); watch(); if (seen[e] >= n) target = i; }
        if (target < 0) { fprintf(stderr, "seed %d has no %s %d\n", seed, ev, n); return; }
        start((u32)seed, hero);
        for (at = 0; at < target + off; at++) { if (over_now()) hh_bot(0); hh_tick(); }
        SFX = 0;
    }
    for (int f = 0, skipped = 0; f < len; ) {
        if (e == E_PICK && f && f % 31 == 0) { G.sel = (G.sel + 1) % NHERO; SFX |= 1u << Z_UI; }
        if (over_now()) { hh_bot(0); hh_keys(0); hh_stick(0, 0); }      /* stay on the last screen */
        hh_tick();
        if (!still && (G.scene == HH_CARDS || G.scene == HH_DOOR) && skipped++ < 6000) { SFX = 0; continue; }
        if (nc) { G.toast_t = 0; G.task[0] = 0; }          /* one voice at a time */
        hh_frame();
        const short *v = vn >= (f + 1) * 735 ? voice + f * 735 : 0;
        int loud = 0; if (v) for (int i = 0; i < 735; i += 3) loud = imax(loud, iabs(v[i]));
        if (strchr(flags, 'f')) face(loud, f);
        if (nc) {
            int span = vn ? imin(len, vn / 735) : len, k = 0, acc = 0;
            for (k = 0; k < nc - 1; k++) { acc += (int)strlen(caps[k]) + 4; if (f < acc * span / total) break; }
            caption(caps[k], strchr(flags, 'f') ? H - 32 : G.scene == HH_GAME ? H - 46 : H - 62, strchr(flags, 'f') ? C_i : C_y, strchr(flags, 'f') ? W - 88 : W);
        }
        one_frame(v, strchr(flags, 'd') != 0, strchr(flags, 'o') && f > len - 60 ? (len - f) * 256 / 60 : strchr(flags, 'i') && f < 30 ? f * 256 / 30 : 256);
        f++;
    }
    fprintf(stderr, "SHOT %s %d at tick %d, %d frames, night ends scene %d\n", ev, n, at, len, G.scene);
}
int main(int c, char **v) {
    if (c < 4) return 1;
    if (!strcmp(v[1], "gif")) {
        int from = atoi(v[6]) * 60, n = atoi(v[7]) * 60, step = 60 / atoi(v[8]);
        hh_boot((u32)atoi(v[2])); hh_size(atoi(v[4]), atoi(v[5])); begin(atoi(v[3])); town_again(); hh_bot(1);
        for (int at = 0; at < from + n && !over_now(); at++) { hh_tick(); if (at >= from && at % step == 0 && (c < 10 || G.scene == HH_PLAY)) fwrite(hh_frame(), 4, (size_t)(G.vw * G.vh), stdout); }
        return 0;
    }
    if (!strcmp(v[1], "scan")) {
        for (int s = atoi(v[3]); s <= atoi(v[4]); s++) {
            int last[E_ALL] = {0};
            start((u32)s, atoi(v[2])); printf("seed %d:", s);
            while (!over_now() && G.tick < 90000) { hh_tick(); watch(); for (int e = 1; e < E_ALL; e++) if (e != E_SECOND && e != E_CARDS && e != E_DOOR && seen[e] > last[e]) { last[e] = seen[e]; if (e != E_SNUFF || seen[e] < 2) printf(" %s%d@%d", EV[e], seen[e], secs()); } }
            printf(" | %s hp %d first pals %s %s\n", G.scene == HH_DAWN ? "WON" : "LOST", G.hp, PALNAME[G.pals[0].kind], PALNAME[G.pals[1].kind]);
        }
        return 0;
    }
    if (!strcmp(v[1], "night")) {
        open_out(v[4]); start((u32)atoi(v[2]), atoi(v[3]));
        G.scene = HH_TITLE; hh_bot(0); for (int i = 0; i < 200; i++) hh_tick();
        for (int i = 0; i < 240; i++) { hh_tick(); hh_frame(); one_frame(0, 0, imin(256, i * 8)); }
        start((u32)atoi(v[2]), atoi(v[3]));
        for (int end = 0; end < 420; ) { hh_tick(); if (over_now()) { end++; if (G.card_t > 150) G.card_t = 100; } hh_frame(); one_frame(0, 0, end > 360 ? (420 - end) * 256 / 60 : 256); }
    } else {
        char line[1200]; FILE *f = fopen(v[2], "r"); if (!f) return 1;
        open_out(v[3]); LOCK = c > 4 ? atoi(v[4]) : 0;
        while (fgets(line, sizeof line, f)) if (line[0] != '#' && line[0] != '\n') shot(line);
        fclose(f);
    }
    pclose(pic); fclose(snd);
    char cmd[900]; const char *o = v[!strcmp(v[1], "night") ? 4 : 3];
    snprintf(cmd, sizeof cmd, "ffmpeg -v error -y -i '%s.video.mp4' -f s16le -ar 44100 -ac 1 -i '%s.raw' -c:v copy -af loudnorm=I=-16:TP=-1.5 -ar 48000 -ac 2 -c:a aac -b:a 160k -movflags +faststart -shortest '%s.mp4' && rm '%s.video.mp4' '%s.raw'", o, o, o, o, o);
    fprintf(stderr, "%.1f seconds\n", samples / (double)RATE);
    return system(cmd) != 0;
}
