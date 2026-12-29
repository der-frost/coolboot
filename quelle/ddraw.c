#define WIN32_LEAN_AND_MEAN
#define WINVER 0x0600
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <wchar.h>
#include <string.h>

#define ANZAHL(feld) (sizeof(feld) / sizeof((feld)[0]))

static HINSTANCE eigene_dll;

#include "exporte.h"
#include "umbiegen.h"
#include "parken.h"
#include "fallout.h"

static BOOL parken_erlaubt(HWND h)
{
    BOOL (WINAPI *lage)(HWND, WINDOWINFO *) = user32_direkt("GetWindowInfo");
    WINDOWINFO info;
    info.cbSize = sizeof(info);
    return IsWindowVisible(h) && !GetWindow(h, GW_OWNER) && !(fensterwert(h, GWL_STYLE) & WS_CHILD) && lage(h, &info)
        && info.rcClient.right - info.rcClient.left >= 320 && info.rcClient.bottom - info.rcClient.top >= 200;
}

static void innen_laut_cnc(HWND h, RECT *r)
{
    POINT ecke = { 0, 0 };
    GetClientRect(h, r);
    ClientToScreen(h, &ecke);
    OffsetRect(r, ecke.x, ecke.y);
}

static BOOL versatz(HWND h, POINT *p)
{
    WINDOWINFO info;
    RECT laut_cnc;

    info.cbSize = sizeof(info);
    if (!h || !GetWindowInfo(h, &info)) return FALSE;
    innen_laut_cnc(h, &laut_cnc);
    p->x = info.rcClient.left - laut_cnc.left;
    p->y = info.rcClient.top - laut_cnc.top;
    return TRUE;
}

static BOOL WINAPI neu_GetWindowInfo(HWND h, WINDOWINFO *info)
{
    BOOL ok = GetWindowInfo(h, info);
    if (ok) {
        GetWindowRect(h, &info->rcWindow);
        innen_laut_cnc(h, &info->rcClient);
    }
    return ok;
}

static HWND desktop_als_null(HWND h)
{
    return h && GetClassLongA(h, GCW_ATOM) == 32769 ? NULL : h;
}

static int WINAPI neu_MapWindowPoints(HWND von, HWND nach, POINT *p, UINT anzahl)
{
    return MapWindowPoints(desktop_als_null(von), desktop_als_null(nach), p, anzahl);
}

static BOOL WINAPI neu_GetDCOrgEx(HDC dc, POINT *p)
{
    BOOL ok = GetDCOrgEx(dc, p);
    POINT v;
    if (ok && versatz(WindowFromDC(dc), &v)) {
        p->x -= v.x;
        p->y -= v.y;
    }
    return ok;
}

static int WINAPI neu_GetRandomRgn(HDC dc, HRGN region, int art)
{
    int ok = GetRandomRgn(dc, region, art);
    POINT v;
    if (ok == 1 && versatz(WindowFromDC(dc), &v)) OffsetRgn(region, -v.x, -v.y);
    return ok;
}

static Ersatz ersatz[] = {
    { "user32.dll", "GetWindowInfo", neu_GetWindowInfo },
    { "user32.dll", "MapWindowPoints", neu_MapWindowPoints },
    { "gdi32.dll", "GetDCOrgEx", neu_GetDCOrgEx },
    { "gdi32.dll", "GetRandomRgn", neu_GetRandomRgn },
    { "kernel32.dll", "GetProcAddress", neu_GetProcAddress },
    PARKEN_ERSATZ,
};

static int WINAPI cnc_MapWindowPoints(HWND von, HWND nach, POINT *p, UINT anzahl)
{
    int (WINAPI *echt)(HWND, HWND, POINT *, UINT) = user32_direkt("MapWindowPoints");
    int ergebnis = echt(von, nach, p, anzahl), richtung = 0;
    POINT v;
    UINT i;

    if (nach && !desktop_als_null(nach) && versatz(von, &v)) richtung = -1;
    else if (von && !desktop_als_null(von) && versatz(nach, &v)) richtung = 1;
    for (i = 0; richtung && i < anzahl; i++) {
        p[i].x += richtung * v.x;
        p[i].y += richtung * v.y;
    }
    return ergebnis;
}

static BOOL WINAPI cnc_GetCursorPos(POINT *p)
{
    BOOL (WINAPI *echt)(POINT *) = user32_direkt("GetCursorPos");
    return park_maus(p) ? TRUE : echt(p);
}

static BOOL WINAPI cnc_SetCursorPos(int x, int y)
{
    BOOL (WINAPI *echt)(int, int) = user32_direkt("SetCursorPos");
    if (!park.fenster) return im_vordergrund() ? echt(x, y) : TRUE;
    park.maus.x = x;
    park.maus.y = y;
    return TRUE;
}

static HWND WINAPI cnc_GetForegroundWindow(void)
{
    return park.fenster ? park.fenster : wirklich_vorn();
}

static Ersatz cnc_ersatz[] = {
    { "user32.dll", "MapWindowPoints", cnc_MapWindowPoints },
    { "user32.dll", "GetCursorPos", cnc_GetCursorPos },
    { "user32.dll", "SetCursorPos", cnc_SetCursorPos },
    { "user32.dll", "GetForegroundWindow", cnc_GetForegroundWindow },
};

#define ALLE(X) \
    X(AcquireDDThreadLock) X(CompleteCreateSysmemSurface) X(D3DParseUnknownCommand) X(DDEnableZoom) \
    X(DDGetProcAddress) X(DDInternalLock) X(DDInternalUnlock) X(DDIsWindowed) X(DirectDrawCreate) \
    X(DirectDrawCreateClipper) X(DirectDrawCreateEx) X(DirectDrawEnumerateA) X(DirectDrawEnumerateExA) \
    X(DirectDrawEnumerateExW) X(DirectDrawEnumerateW) X(DirectInput8Create) X(DirectInputCreateA) \
    X(DirectInputCreateEx) X(DirectInputCreateW) X(ReleaseDDThreadLock)

#define ZIEL(name) static void *ziel_##name;
ALLE(ZIEL)

#define EINTRAG(name) { #name, &ziel_##name },
static struct { const char *name; void **ziel; } ziele[] = { ALLE(EINTRAG) };

static void cnc_laden(void)
{
    WCHAR pfad[MAX_PATH + 16];
    WCHAR *ende;
    int i;

    if (auslassen || !GetModuleFileNameW(eigene_dll, pfad, MAX_PATH)) return;
    ende = wcsrchr(pfad, L'\\');
    wcscpy(ende ? ende + 1 : pfad, L"dxwnd_cnc.dll");
    auslassen = LoadLibraryW(pfad);
    if (!auslassen) return;
    originale_suchen(cnc_ersatz, ANZAHL(cnc_ersatz));
    importe_tauschen(auslassen, cnc_ersatz, ANZAHL(cnc_ersatz));
    for (i = 0; i < ANZAHL(ziele); i++) *ziele[i].ziel = (void *)GetProcAddress(auslassen, ziele[i].name);
}

LANGID WINAPI GetUserDefaultUILanguage(void);

static void vorbereiten(void)
{
    cnc_laden();
    if (!auslassen) {
        BOOL deutsch = (GetUserDefaultUILanguage() & 0x3FF) == 7;
        MessageBoxW(NULL, deutsch
                    ? L"Im Spielordner fehlt die Datei dxwnd_cnc.dll. Vielleicht hat ein Virenscanner sie entfernt.\n\n"
                      L"Starte das Spiel einmal mit coolboot, dann ist sie wieder da."
                    : L"The file dxwnd_cnc.dll is missing from the game folder. Maybe a virus scanner removed it.\n\n"
                      L"Start the game with coolboot once to bring it back.",
                    L"coolboot", MB_ICONERROR | MB_SETFOREGROUND);
        ExitProcess(1);
    }
    spiel_umbiegen(ersatz, ANZAHL(ersatz));
    parken_vorbereiten(GetCurrentThreadId());
}

#define SPRUNG(name) \
    __declspec(dllexport) void name(void) { vorbereiten(); __asm__("leave\n\tjmp *%0" : : "m"(ziel_##name)); }
ALLE(SPRUNG)

BOOL WINAPI DllMain(HINSTANCE dll, DWORD grund, LPVOID reserviert)
{
    if (grund == DLL_PROCESS_ATTACH) {
        eigene_dll = dll;
        DisableThreadLibraryCalls(dll);
        if (!aufloesungspatch()) cnc_laden();
        if (auslassen) spiel_umbiegen(ersatz, ANZAHL(ersatz));
    }
    return TRUE;
}
