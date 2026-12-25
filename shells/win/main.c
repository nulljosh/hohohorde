/* The Windows app: one window, the keys, a game pad and sound, straight on the system. No libraries to install. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <mmsystem.h>
#include <xinput.h>
#include <stdlib.h>
#include "hohohorde.h"
#include "../check.h"
static unsigned held, tapped; static int w = 480, h = 270; static char kept[MAX_PATH + 40];
static HWAVEOUT wave; static WAVEHDR head[4]; static short sound[4][1024];
static unsigned flipped[640 * 480];
static DWORD (WINAPI *pad_state)(DWORD, XINPUT_STATE *);
static unsigned bit_of(WPARAM k) {
    switch (k) {
    case VK_UP: case 'W': return HH_UP; case VK_DOWN: case 'S': return HH_DOWN; case VK_LEFT: case 'A': return HH_LEFT; case VK_RIGHT: case 'D': return HH_RIGHT;
    case VK_RETURN: case VK_SPACE: return HH_A; case VK_ESCAPE: case 'P': return HH_B; case '1': return HH_1; case '2': return HH_2; case '3': return HH_3; case 'M': return HH_MUTE;
    }
    return 0;
}
static void full(HWND win) {
    static WINDOWPLACEMENT was = {sizeof was}; DWORD st = (DWORD)GetWindowLongA(win, GWL_STYLE);
    if (st & WS_OVERLAPPEDWINDOW) {
        MONITORINFO m = {sizeof m}; GetWindowPlacement(win, &was); GetMonitorInfoA(MonitorFromWindow(win, MONITOR_DEFAULTTOPRIMARY), &m);
        SetWindowLongA(win, GWL_STYLE, (LONG)(st & ~WS_OVERLAPPEDWINDOW)); SetWindowPos(win, HWND_TOP, m.rcMonitor.left, m.rcMonitor.top, m.rcMonitor.right - m.rcMonitor.left, m.rcMonitor.bottom - m.rcMonitor.top, SWP_FRAMECHANGED);
    } else { SetWindowLongA(win, GWL_STYLE, (LONG)(st | WS_OVERLAPPEDWINDOW)); SetWindowPlacement(win, &was); SetWindowPos(win, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED); }
}
static LRESULT CALLBACK on(HWND win, UINT m, WPARAM a, LPARAM b) {
    RECT r;
    switch (m) {
    case WM_DESTROY: PostQuitMessage(0); return 0;
    case WM_KEYDOWN: if (a == VK_F11 && !(b >> 30 & 1)) full(win); if (!(b >> 30 & 1)) { held |= bit_of(a); tapped |= bit_of(a); } return 0;
    case WM_KEYUP: held &= ~bit_of(a); return 0;
    case WM_KILLFOCUS: held = 0; if (hh_look(HH_SCENE) == HH_PLAY) tapped |= HH_B; return 0;
    case WM_ERASEBKGND: return 1;
    case WM_LBUTTONDOWN: SetCapture(win); /* fall through */
    case WM_MOUSEMOVE: case WM_LBUTTONUP:
        if (m == WM_LBUTTONUP) ReleaseCapture();
        if (m == WM_MOUSEMOVE && !(a & MK_LBUTTON)) return 0;
        GetClientRect(win, &r); if (r.right && r.bottom) hh_touch(GET_X_LPARAM(b) * w / r.right, GET_Y_LPARAM(b) * h / r.bottom, m != WM_LBUTTONUP);
        return 0;
    }
    return DefWindowProcA(win, m, a, b);
}
static unsigned pad(void) {
    XINPUT_STATE s; unsigned k;
    if (!pad_state || pad_state(0, &s)) return 0;
    hh_stick(s.Gamepad.sThumbLX / 128, -s.Gamepad.sThumbLY / 128); k = s.Gamepad.wButtons;
    return (k & XINPUT_GAMEPAD_DPAD_UP ? HH_UP : 0) | (k & XINPUT_GAMEPAD_DPAD_DOWN ? HH_DOWN : 0) | (k & XINPUT_GAMEPAD_DPAD_LEFT ? HH_LEFT : 0) | (k & XINPUT_GAMEPAD_DPAD_RIGHT ? HH_RIGHT : 0) | (k & XINPUT_GAMEPAD_A ? HH_A : 0) | (k & XINPUT_GAMEPAD_START ? HH_B : 0);
}
static void draw(HWND win) {
    RECT r; GetClientRect(win, &r); if (!r.right || !r.bottom) return;
    int s = (r.bottom + 135) / 270; if (s < 1) s = 1;
    while (r.right / s > 640 || r.bottom / s > 480) s++;
    w = r.right / s; h = r.bottom / s; hh_size(w, h);
    if (w < 120) w = 120;
    if (h < 120) h = 120;
    const unsigned char *p = hh_frame();
    for (int i = 0; i < w * h; i++) flipped[i] = (unsigned)p[i * 4] << 16 | (unsigned)p[i * 4 + 1] << 8 | p[i * 4 + 2];
    BITMAPINFO b = {{sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB, 0, 0, 0, 0, 0}, {{0, 0, 0, 0}}};
    HDC dc = GetDC(win); SetStretchBltMode(dc, COLORONCOLOR); StretchDIBits(dc, 0, 0, r.right, r.bottom, 0, 0, w, h, flipped, &b, DIB_RGB_COLORS, SRCCOPY); ReleaseDC(win, dc);
}
int WINAPI WinMain(HINSTANCE me, HINSTANCE x, LPSTR line, int show) {
    (void)x; MSG m; LARGE_INTEGER f, last, now; double owed = 0; unsigned char b[64]; FILE *o; int n;
    if (strstr(line, "--check")) { AttachConsole(ATTACH_PARENT_PROCESS); return self_check(); }
    SetProcessDPIAware(); hh_boot(GetTickCount());
    snprintf(kept, sizeof kept, "%s\\Ho Ho Horde.save", getenv("APPDATA") ? getenv("APPDATA") : ".");
    if ((o = fopen(kept, "rb"))) { n = (int)fread(b, 1, 64, o); fclose(o); hh_load(b, n); }
    WNDCLASSA c = {0}; c.lpfnWndProc = on; c.hInstance = me; c.lpszClassName = "hohohorde"; c.hCursor = LoadCursorA(0, (LPCSTR)IDC_ARROW); RegisterClassA(&c);
    HWND win = CreateWindowA("hohohorde", "Ho Ho Horde", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1220, 720, 0, 0, me, 0); ShowWindow(win, show);
    HMODULE xi = LoadLibraryA("xinput1_4.dll"); if (xi) pad_state = (DWORD (WINAPI *)(DWORD, XINPUT_STATE *))(void *)GetProcAddress(xi, "XInputGetState");
    WAVEFORMATEX wf = {WAVE_FORMAT_PCM, 1, 44100, 88200, 2, 16, 0};
    if (!waveOutOpen(&wave, WAVE_MAPPER, &wf, 0, 0, CALLBACK_NULL)) for (int i = 0; i < 4; i++) { head[i].lpData = (LPSTR)sound[i]; head[i].dwBufferLength = 2048; waveOutPrepareHeader(wave, &head[i], sizeof *head); head[i].dwFlags |= WHDR_DONE; }
    timeBeginPeriod(1); QueryPerformanceFrequency(&f); QueryPerformanceCounter(&last);
    for (;;) {
        while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) return 0; TranslateMessage(&m); DispatchMessageA(&m); }
        if (wave) for (int i = 0; i < 4; i++) if (head[i].dwFlags & WHDR_DONE) { hh_sound(sound[i], 1024, 44100); head[i].dwFlags &= ~(DWORD)WHDR_DONE; waveOutWrite(wave, &head[i], sizeof *head); }
        QueryPerformanceCounter(&now); owed += (double)(now.QuadPart - last.QuadPart) * 60 / (double)f.QuadPart; last = now; if (owed > 5) owed = 5;
        if (owed < 1) { Sleep(1); continue; }
        while (owed >= 1) { hh_keys(held | tapped | pad()); hh_tick(); tapped = 0; owed--; }
        draw(win);
        if (hh_look(HH_SAVE_DIRTY) && (o = fopen(kept, "wb"))) { n = hh_save(b); fwrite(b, 1, (size_t)n, o); fclose(o); }
    }
}
