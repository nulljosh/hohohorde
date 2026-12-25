/* Ho Ho Horde: the whole game behind eight calls. No libc, no floats, no allocation.
 *
 * The core keeps its own picture (RGBA, any size up to HH_MAXW by HH_MAXH art pixels) and its own sound.
 * A shell does four things: sends input, calls hh_tick 60 times a second, shows hh_frame, plays hh_sound.
 * The same seed and the same input give the same game on every machine.
 */
#ifndef HOHOHORDE_H
#define HOHOHORDE_H

#define HH_VERSION "0.1.0"

enum { HH_UP = 1, HH_DOWN = 2, HH_LEFT = 4, HH_RIGHT = 8, HH_A = 16, HH_B = 32, HH_1 = 64, HH_2 = 128, HH_3 = 256, HH_MUTE = 512 };
/* hh_look: what a shell or a check may ask. */
enum { HH_SCENE, HH_TICKS, HH_HP, HH_LIT, HH_LEVEL, HH_KILLS, HH_ENEMIES, HH_TIME, HH_FOUND, HH_CAUGHT, HH_WON, HH_BOSS_HP, HH_HERO, HH_MUSIC_ON, HH_SAVE_DIRTY, HH_SHAKE };
enum { HH_TITLE, HH_PICK, HH_PLAY, HH_CARDS, HH_DOOR, HH_PAUSE, HH_LOST, HH_DAWN, HH_GAME };

void hh_boot(unsigned seed);
void hh_size(int w, int h);                 /* the picture, in art pixels */
void hh_safe(int top, int bottom, int left, int right); /* art pixels a notch or a home bar covers; none unless a phone says so */
void hh_keys(unsigned held);                /* which buttons are down now */
void hh_stick(int x, int y);                /* a game pad, -256 to 256 each way */
void hh_touch(int x, int y, int down);      /* a finger or the mouse, in art pixels */
void hh_tick(void);                         /* one sixtieth of a second */
const unsigned char *hh_frame(void);        /* draws; returns w * h * 4 bytes, R G B A */
void hh_sound(short *out, int n, int rate); /* n mono samples at this rate */
int hh_look(int what);
int hh_save(unsigned char *out);            /* up to 64 bytes: best nights, settings */
void hh_load(const unsigned char *in, int n);
void hh_bot(int on);                        /* the game plays itself: checks, films, the page's attract mode */
unsigned hh_hash(void);                     /* of the picture as last drawn */

#endif
