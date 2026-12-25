/* Linux, the Steam Deck, and anything else with SDL2. cc -O2 -Icore shells/sdl/main.c core/hohohorde.c $(sdl2-config --cflags --libs) -o hohohorde */
#include <SDL.h>
#include <stdlib.h>
#include <time.h>
#include "hohohorde.h"
#include "../check.h"
static void more(void *u, Uint8 *b, int n) { (void)u; hh_sound((short *)(void *)b, n / 2, 44100); }
static unsigned bit_of(SDL_Scancode k) {
    switch (k) {
    case SDL_SCANCODE_UP: case SDL_SCANCODE_W: return HH_UP; case SDL_SCANCODE_DOWN: case SDL_SCANCODE_S: return HH_DOWN;
    case SDL_SCANCODE_LEFT: case SDL_SCANCODE_A: return HH_LEFT; case SDL_SCANCODE_RIGHT: case SDL_SCANCODE_D: return HH_RIGHT;
    case SDL_SCANCODE_RETURN: case SDL_SCANCODE_SPACE: return HH_A; case SDL_SCANCODE_ESCAPE: case SDL_SCANCODE_P: return HH_B;
    case SDL_SCANCODE_1: return HH_1; case SDL_SCANCODE_2: return HH_2; case SDL_SCANCODE_3: return HH_3; case SDL_SCANCODE_M: return HH_MUTE; default: return 0;
    }
}
int main(int c, char **v) {
    if (c > 1 && !strcmp(v[1], "--check")) return self_check();
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER)) { fprintf(stderr, "%s\n", SDL_GetError()); return 1; }
    hh_boot((unsigned)time(NULL));
    char kept[1024]; char *dir = SDL_GetPrefPath("jaybulb", "hohohorde"); snprintf(kept, sizeof kept, "%ssave", dir ? dir : ""); SDL_free(dir);
    unsigned char b[64]; FILE *o = fopen(kept, "rb"); if (o) { int n = (int)fread(b, 1, 64, o); fclose(o); hh_load(b, n); }
    SDL_Window *win = SDL_CreateWindow("Ho Ho Horde", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1200, 675, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    SDL_Renderer *r = SDL_CreateRenderer(win, -1, SDL_RENDERER_PRESENTVSYNC); if (!r) r = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    SDL_Texture *t = NULL; SDL_GameController *pad = NULL; SDL_AudioSpec want = {0}; want.freq = 44100; want.format = AUDIO_S16SYS; want.channels = 1; want.samples = 1024; want.callback = more;
    SDL_AudioDeviceID a = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0); if (a) SDL_PauseAudioDevice(a, 0);
    unsigned held = 0, tapped = 0; int w = 0, h = 0, pw, ph, ww, wh; double owed = 0; Uint64 last = SDL_GetPerformanceCounter();
    for (SDL_Event e;;) {
        SDL_GetRendererOutputSize(r, &pw, &ph); SDL_GetWindowSize(win, &ww, &wh);
        while (SDL_PollEvent(&e)) switch (e.type) {
        case SDL_QUIT: return 0;
        case SDL_KEYDOWN: if (e.key.repeat) break; if (e.key.keysym.scancode == SDL_SCANCODE_F11) SDL_SetWindowFullscreen(win, SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN_DESKTOP ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP); held |= bit_of(e.key.keysym.scancode); tapped |= bit_of(e.key.keysym.scancode); break;
        case SDL_KEYUP: held &= ~bit_of(e.key.keysym.scancode); break;
        case SDL_CONTROLLERDEVICEADDED: if (!pad) pad = SDL_GameControllerOpen(e.cdevice.which); break;
        case SDL_CONTROLLERDEVICEREMOVED: if (pad) SDL_GameControllerClose(pad); pad = NULL; break;
        case SDL_WINDOWEVENT: if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST) { held = 0; if (hh_look(HH_SCENE) == HH_PLAY) tapped |= HH_B; } break;
        case SDL_MOUSEBUTTONDOWN: case SDL_MOUSEBUTTONUP: hh_touch(e.button.x * w / ww, e.button.y * h / wh, e.type == SDL_MOUSEBUTTONDOWN); break;
        case SDL_MOUSEMOTION: if (e.motion.state & SDL_BUTTON_LMASK) hh_touch(e.motion.x * w / ww, e.motion.y * h / wh, 1); break;
        }
        unsigned p = 0;
        if (pad) {
            static const struct { SDL_GameControllerButton b; unsigned k; } M[6] = {{SDL_CONTROLLER_BUTTON_DPAD_UP, HH_UP}, {SDL_CONTROLLER_BUTTON_DPAD_DOWN, HH_DOWN}, {SDL_CONTROLLER_BUTTON_DPAD_LEFT, HH_LEFT}, {SDL_CONTROLLER_BUTTON_DPAD_RIGHT, HH_RIGHT}, {SDL_CONTROLLER_BUTTON_A, HH_A}, {SDL_CONTROLLER_BUTTON_START, HH_B}};
            for (int i = 0; i < 6; i++) if (SDL_GameControllerGetButton(pad, M[i].b)) p |= M[i].k;
            hh_stick(SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX) / 128, SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY) / 128);
        }
        Uint64 now = SDL_GetPerformanceCounter(); owed += (double)(now - last) * 60 / (double)SDL_GetPerformanceFrequency(); last = now; if (owed > 5) owed = 5;
        if (owed < 1) { SDL_Delay(1); continue; }
        while (owed >= 1) { hh_keys(held | tapped | p); hh_tick(); tapped = 0; owed--; }
        int s = (ph + 135) / 270; if (s < 1) s = 1;
        while (pw / s > 640 || ph / s > 480) s++;
        int nw = SDL_max(120, pw / s), nh = SDL_max(120, ph / s);
        if (nw != w || nh != h || !t) { w = nw; h = nh; hh_size(w, h); if (t) SDL_DestroyTexture(t); t = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, w, h); SDL_SetTextureScaleMode(t, SDL_ScaleModeNearest); }
        SDL_UpdateTexture(t, NULL, hh_frame(), w * 4); SDL_RenderCopy(r, t, NULL, NULL); SDL_RenderPresent(r);
        if (hh_look(HH_SAVE_DIRTY) && (o = fopen(kept, "wb"))) { int n = hh_save(b); fwrite(b, 1, (size_t)n, o); fclose(o); }
    }
}
