#define WIN32_LEAN_AND_MEAN
#define WINVER 0x0600
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <wchar.h>
#include <string.h>
#include "d3d9_klein.h"
#include "teile.h"

#define ANZAHL(feld) (sizeof(feld) / sizeof((feld)[0]))
#define MAUS_RAD_QUER 0x020E

static HINSTANCE eigene_dll;

static volatile char modus_text[] = "DXWND_ALTERNATIVE_MODUS=V";
#define MIT_RAHMEN (modus_text[sizeof(modus_text) - 2] == 'F')

static volatile char bremse_text[] = "DXWND_ALTERNATIVE_BREMSE=N";
#define GEBREMST (bremse_text[sizeof(bremse_text) - 2] == 'J')

#ifdef MIT_ANZEIGEN
static volatile char breitbild_text[] = "DXWND_ALTERNATIVE_BREITBILD=N";
#define BREITBILD (breitbild_text[sizeof(breitbild_text) - 2] == 'J')

static volatile char anzeigen_text[] = "DXWND_ALTERNATIVE_ANZEIGEN=N";
#define GROESSER (anzeigen_text[sizeof(anzeigen_text) - 2] == 'J')

#endif

#if defined(SPIEL_FEAR) || defined(SPIEL_FALLOUT2)
static volatile char anzeigen_text[] = "DXWND_ALTERNATIVE_ANZEIGEN=N";
#define GROESSER (anzeigen_text[sizeof(anzeigen_text) - 2] == 'J')
#endif

#ifdef MIT_HITMAN
static volatile char controller_text[] = "DXWND_ALTERNATIVE_CONTROLLER=N";
#define CONTROLLER (controller_text[sizeof(controller_text) - 2] == 'J')

static volatile char intro_text[] = "DXWND_ALTERNATIVE_INTRO=N";
#define INTRO_WEG (intro_text[sizeof(intro_text) - 2] == 'J')

static volatile char vorher_text[] = "DXWND_ALTERNATIVE_VORHER=00000x00000";
#endif

#if defined(SPIEL_ABSOLUTION) || defined(SPIEL_CODENAME) || defined(SPIEL_FALLOUT2) || defined(SPIEL_LEGOBATMAN)
static volatile char intro_text[] = "DXWND_ALTERNATIVE_INTRO=N";
#define INTRO_WEG (intro_text[sizeof(intro_text) - 2] == 'J')
#endif

#ifdef SPIEL_LEGOBATMAN
static volatile char grenze_text[] = "DXWND_ALTERNATIVE_GRENZE=N";
#define GRENZE (grenze_text[sizeof(grenze_text) - 2] == 'J')
#endif

#ifdef SPIEL_MAFIA
static volatile char sichtweite_text[] = "DXWND_ALTERNATIVE_SICHTWEITE=N";
#define WEITER (sichtweite_text[sizeof(sichtweite_text) - 2] == 'J')
#endif

#ifdef MIT_SYBERIA
static volatile char kanten_text[] = "DXWND_ALTERNATIVE_KANTEN=N";
#define KANTEN (kanten_text[sizeof(kanten_text) - 2] == 'J')
#endif

static struct {
    BOOL aktiv;
    HWND fenster;
    HWND bild;
    WNDPROC alt_proc;
    BOOL unicode;
    LONG alt_stil, alt_exstil;
    LONG stil_spiel;
    RECT alt_lage;
    HMENU alt_menue;
    BOOL eigene_aenderung;
    int breite, hoehe;
    BOOL neue_groesse;
    BOOL ausschnitte;
    RECT schirm;
    RECT sicht;
    int gelegt_b, gelegt_h;
    int zeiger_dazu;
    BOOL maus_gesetzt;
    POINT maus_spiel, maus_schirm;
} z;

#ifdef MIT_SYBERIA
static HWND sy_bildfenster;
#ifdef SPIEL_SYBERIA2
static BOOL s2_vollbild;
#endif
#endif

#include "exporte.h"
#include "umbiegen.h"
#include "parken.h"
#include "tasten.h"

static BOOL parken_erlaubt(HWND h)
{
    return z.aktiv && h == z.fenster;
}

#ifdef MIT_ANZEIGEN
static void contracts_form(int *b, int *h);
static void anzeigen_fenster(int *b, int *h);
#endif
#ifdef SPIEL_ABSOLUTION
static void abs_form(int *b, int *h);
static void abs_fenstergroesse(int *b, int *h);
static BOOL abs_maus_lesen(POINT *p);
static BOOL abs_maus_setzen(int x, int y);
static BOOL abs_meldung(HWND fenster, UINT meldung, WPARAM w, LPARAM l);
#endif
#ifdef SPIEL_CODENAME
static BOOL codename_maus(POINT *p);
static BOOL codename_maus_setzen(void);
static BOOL codename_zeiger(void);
#endif
#ifdef SPIEL_FEAR2
static BOOL fear2_maus(POINT *p);
static BOOL fear2_gesetzt(void);
#endif
#ifdef MIT_SYBERIA
static BOOL syberia_maus_lesen(POINT *p);
static BOOL syberia_zeiger(void);
static BOOL syberia_meldung(UINT meldung, WPARAM w);
static BOOL syberia_lage(HWND h, int x, int y, int b, int hoch);
static HWND WINAPI neu_SetParent(HWND h, HWND eltern);
static void alte_eingabe_umbiegen(void);
#endif
#ifdef SPIEL_SYBERIA2
static void WINAPI s2_BinkSetSoundTrack(DWORD anzahl, DWORD *spuren);
#endif

static void bildform(int *b, int *h)
{
    *b = z.breite;
    *h = z.hoehe;
    contracts_form(b, h);
}

static void einpassen(void)
{
    int sb = z.schirm.right - z.schirm.left, sh = z.schirm.bottom - z.schirm.top;
    int b = sb, h = sh, fb, fh;

    bildform(&fb, &fh);
    if (sb * fh > sh * fb) b = (fb * sh + fh / 2) / fh;
    else h = (fh * sb + fb / 2) / fb;
    if (b < 1) b = 1;
    if (h < 1) h = 1;

    z.sicht.left = (sb - b) / 2;
    z.sicht.top = (sh - h) / 2;
    z.sicht.right = z.sicht.left + b;
    z.sicht.bottom = z.sicht.top + h;
}

static int begrenzt(int wert, int ende)
{
    if (wert < 0) return 0;
    return wert < ende ? wert : ende - 1;
}

static void zu_spiel(POINT *p)
{
    int b = z.sicht.right - z.sicht.left, h = z.sicht.bottom - z.sicht.top;

    if (z.maus_gesetzt && p->x == z.maus_schirm.x && p->y == z.maus_schirm.y) {
        *p = z.maus_spiel;
        return;
    }
#ifdef SPIEL_FEAR2
    if (fear2_maus(p)) return;
#endif
    p->x = begrenzt(p->x - z.schirm.left - z.sicht.left, b) * z.breite / b;
    p->y = begrenzt(p->y - z.schirm.top - z.sicht.top, h) * z.hoehe / h;
}

static void zu_schirm(POINT *p)
{
    int b = z.sicht.right - z.sicht.left, h = z.sicht.bottom - z.sicht.top;

    p->x = z.schirm.left + z.sicht.left + (begrenzt(p->x, z.breite) * b + b / 2) / z.breite;
    p->y = z.schirm.top + z.sicht.top + (begrenzt(p->y, z.hoehe) * h + h / 2) / z.hoehe;
}

static LONG randloser_stil(LONG stil)
{
    return (stil & ~(WS_CAPTION | WS_THICKFRAME | WS_MAXIMIZEBOX | WS_MAXIMIZE | WS_CLIPCHILDREN)) | WS_POPUP;
}

static LONG rahmen_stil(LONG stil, LONG bisher)
{
    return (stil & ~(WS_POPUP | WS_CLIPCHILDREN | WS_MAXIMIZE | WS_MINIMIZE)) | (bisher & (WS_MAXIMIZE | WS_MINIMIZE))
         | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX;
}

static void bild_einpassen(void)
{
    einpassen();
    if (z.bild) SetWindowPos(z.bild, HWND_TOP, z.sicht.left, z.sicht.top, z.sicht.right - z.sicht.left, z.sicht.bottom - z.sicht.top, SWP_NOACTIVATE);
}

static void innenflaeche_lesen(void)
{
    POINT ecke = { 0, 0 };
    RECT r;

    if (IsIconic(z.fenster) || !GetClientRect(z.fenster, &r) || r.right < 1 || r.bottom < 1) return;
    ClientToScreen(z.fenster, &ecke);
    SetRect(&z.schirm, ecke.x, ecke.y, ecke.x + r.right, ecke.y + r.bottom);
    z.maus_gesetzt = FALSE;
    bild_einpassen();
}

static void mit_rahmen_hinlegen(const RECT *platz)
{
    int pb = platz->right - platz->left, ph = platz->bottom - platz->top;
    int b, h, rb, rh, i;
    RECT r = { 0, 0, 0, 0 };

    bildform(&b, &h);
    anzeigen_fenster(&b, &h);
    AdjustWindowRectEx(&r, GetWindowLongA(z.fenster, GWL_STYLE), FALSE, GetWindowLongA(z.fenster, GWL_EXSTYLE));
    rb = r.right - r.left;
    rh = r.bottom - r.top;
    if (b > pb - rb) { h = MulDiv(h, pb - rb, b); b = pb - rb; }
    if (h > ph - rh) { b = MulDiv(b, ph - rh, h); h = ph - rh; }

    for (i = 0; i < 2; i++) {
        SetWindowPos(z.fenster, HWND_NOTOPMOST, platz->left + (pb - b - rb) / 2, platz->top + (ph - h - rh) / 2, b + rb, h + rh,
                     SWP_FRAMECHANGED | SWP_SHOWWINDOW);
        GetClientRect(z.fenster, &r);
        if (r.right == b && r.bottom == h) break;
        rb += b - r.right;
        rh += h - r.bottom;
    }
    GetClientRect(z.fenster, &r);
    z.gelegt_b = r.right;
    z.gelegt_h = r.bottom;
}

static void zeiger_zeigen(BOOL zeigen)
{
    while (!zeigen && z.zeiger_dazu) {
        ShowCursor(FALSE);
        z.zeiger_dazu--;
    }
    if (!zeigen) return;
    while (ShowCursor(TRUE) <= 0 && z.zeiger_dazu < 100) z.zeiger_dazu++;
    ShowCursor(FALSE);
}

static BOOL nur_rahmen(UINT meldung, WPARAM w, LPARAM l)
{
    if (meldung >= WM_NCMOUSEMOVE && meldung <= WM_NCMBUTTONDBLCLK) return TRUE;
    switch (meldung) {
    case WM_NCCALCSIZE: case WM_NCHITTEST: case WM_NCPAINT: case WM_NCACTIVATE: case WM_GETMINMAXINFO:
        return TRUE;
    case WM_SETCURSOR:
        return LOWORD(l) != HTCLIENT;
    case WM_SYSCOMMAND:
        switch (w & 0xFFF0) {
        case SC_MOVE: case SC_SIZE: case SC_MINIMIZE: case SC_MAXIMIZE: case SC_RESTORE: return TRUE;
        }
    }
    return FALSE;
}

static void balken_malen(HDC dc)
{
    RECT ganz, teil;
    HBRUSH schwarz = (HBRUSH)GetStockObject(BLACK_BRUSH);

    GetClientRect(z.fenster, &ganz);
    teil = ganz; teil.right = z.sicht.left; FillRect(dc, &teil, schwarz);
    teil = ganz; teil.left = z.sicht.right; FillRect(dc, &teil, schwarz);
    teil = ganz; teil.bottom = z.sicht.top; FillRect(dc, &teil, schwarz);
    teil = ganz; teil.top = z.sicht.bottom; FillRect(dc, &teil, schwarz);
}

static void balken_erneuern(void)
{
    RECT r;
    HDC dc;

    if (!GetClientRect(z.fenster, &r) || EqualRect(&r, &z.sicht)) return;
    dc = GetDCEx(z.fenster, NULL, DCX_CACHE);
    if (!dc) return;
    balken_malen(dc);
    ReleaseDC(z.fenster, dc);
}

static BOOL maus_verlangt(void);
static BOOL maus_benutzt(void);
static void eingabe_umbiegen(void);
static void eingabe_anpassen(void);
static void maus_halten(void);
#ifdef SPIEL_RISEN1
static BOOL maus_meldung(UINT meldung);
#endif

#include "spiele.h"
#ifdef SPIEL_RISEN1
#include "ton.h"
#endif
#ifdef MIT_LEISTE
#include "leiste.h"
#endif
#ifdef SPIEL_FALLOUT
#include "fallout.h"
#include "fallout_maus.h"
#endif
#ifdef SPIEL_FALLOUT2
#include "fallout2.h"
#endif
#ifdef MIT_HITMAN
static BOOL contracts_zeiger(void);
static void pad_meldung(UINT meldung, LPARAM l);
#endif

static BOOL zeiger_ruht(void)
{
    static POINT ort;
    static DWORD seit;
    POINT p;

    if (MIT_RAHMEN) return FALSE;
    if (GetCursorPos(&p) && (p.x != ort.x || p.y != ort.y)) {
        ort = p;
        seit = GetTickCount();
    }
    return GetTickCount() - seit > 3000;
}

static BOOL maus_wie_exklusiv(UINT meldung, LPARAM l)
{
    BOOL zeiger = meldung == WM_SETCURSOR && LOWORD(l) == HTCLIENT, vorn;
    if (!zeiger && (meldung < WM_MOUSEFIRST || meldung > MAUS_RAD_QUER)) return FALSE;
    if (!maus_verlangt()) return FALSE;
    if (!zeiger && aufloesungspatch()) return FALSE;
    vorn = im_vordergrund();
    if (!maus_benutzt() && (vorn || !zeiger)) return FALSE;
    if (zeiger) {
        BOOL weg = vorn && (!spiel_ohne_maus() || zeiger_ruht());
        zeiger_zeigen(!weg);
        SetCursor(weg ? NULL : LoadCursorA(NULL, (LPCSTR)IDC_ARROW));
    }
    return TRUE;
}

static void zeiger_verstecken(void)
{
    static BOOL versteckt;
    BOOL ruht = spiel_ohne_maus() && maus_verlangt() && im_vordergrund() && zeiger_ruht() && maus_benutzt();
    POINT p;

    if (ruht && !versteckt && GetCursorPos(&p)) {
        HWND h = WindowFromPoint(p);
        if (h == z.fenster || h == z.bild) PostMessageA(z.fenster, WM_SETCURSOR, (WPARAM)z.fenster, MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
    }
    versteckt = ruht;
}

static BOOL nur_vom_umwandeln(UINT meldung)
{
    switch (meldung) {
    case WM_SIZE: case WM_MOVE: case WM_WINDOWPOSCHANGING: case WM_WINDOWPOSCHANGED: case WM_STYLECHANGING: case WM_STYLECHANGED:
    case WM_SHOWWINDOW: case WM_GETMINMAXINFO: case WM_NCCALCSIZE: case WM_SIZING: case WM_MOVING: case WM_ENTERSIZEMOVE: case WM_EXITSIZEMOVE:
        return TRUE;
    }
    return FALSE;
}

static UINT groesse_meldung;

static void groesse_melden(void)
{
    if (!z.neue_groesse || !spiel_ohne_fenstermeldungen() || ist_blood_money()) return;
    z.neue_groesse = FALSE;
    if (!groesse_meldung) groesse_meldung = RegisterWindowMessageA("DXWND_ALTERNATIVE_GROESSE");
    if (groesse_meldung) PostMessageA(z.fenster, groesse_meldung, 0, 0);
}

static LRESULT CALLBACK fenster_proc(HWND fenster, UINT meldung, WPARAM w, LPARAM l)
{
    WNDPROC alt = z.alt_proc;
    BOOL unicode = z.unicode;

#ifdef SPIEL_ABSOLUTION
    if (abs_meldung(fenster, meldung, w, l)) return 0;
#endif
    if (z.aktiv && fenster == z.fenster) {
        if (groesse_meldung && meldung == groesse_meldung) {
            l = MAKELPARAM(z.breite, z.hoehe);
            return unicode ? CallWindowProcW(alt, fenster, WM_SIZE, SIZE_RESTORED, l) : CallWindowProcA(alt, fenster, WM_SIZE, SIZE_RESTORED, l);
        }
        if (maus_meldung(meldung)) return 0;
#ifdef MIT_SYBERIA
        if (syberia_meldung(meldung, w)) return 0;
#endif
        pad_meldung(meldung, l);
#ifdef MIT_LEISTE
        if (leiste_meldung && meldung == leiste_meldung) {
            leiste_anstossen();
            return 0;
        }
        if (meldung == WM_SYSCOMMAND && (w & 0xFFF0) == SC_KEYMENU && spiel_schaltet_selbst()) return 0;
#endif
        if (meldung == WM_ACTIVATEAPP && !w) maus_halten();
        if (meldung == WM_SYSKEYDOWN && w == VK_MENU) eingabe_freigeben();
#ifndef SPIEL_ABSOLUTION
        if (maus_wie_exklusiv(meldung, l)) return meldung == WM_SETCURSOR;
#endif
        if (meldung == WM_SETCURSOR) zeiger_zeigen(MIT_RAHMEN && LOWORD(l) != HTCLIENT);
        if (meldung == WM_SETCURSOR && LOWORD(l) == HTCLIENT && contracts_zeiger()) return TRUE;
        if (MIT_RAHMEN) {
            if (nur_rahmen(meldung, w, l))
                return unicode ? DefWindowProcW(fenster, meldung, w, l) : DefWindowProcA(fenster, meldung, w, l);
            if (meldung == WM_MOVE || meldung == WM_SIZE) innenflaeche_lesen();
            if (meldung == WM_SIZE) InvalidateRect(fenster, NULL, TRUE);
        }
        if (meldung >= WM_MOUSEFIRST && meldung <= MAUS_RAD_QUER) {
            POINT p;
            p.x = (short)LOWORD(l);
            p.y = (short)HIWORD(l);
            if (meldung != WM_MOUSEWHEEL && meldung != MAUS_RAD_QUER) ClientToScreen(fenster, &p);
#ifdef SPIEL_CODENAME
            if (!codename_maus(&p))
#endif
            zu_spiel(&p);
            l = MAKELPARAM(p.x, p.y);
        }
        else switch (meldung) {
        case WM_ERASEBKGND:
            balken_malen((HDC)w);
            return 1;
        case WM_SIZE:
            if (w != SIZE_MINIMIZED) l = MAKELPARAM(z.breite, z.hoehe);
            break;
        case WM_MOVE:
            if (!IsIconic(fenster)) l = 0;
            break;
        case WM_WINDOWPOSCHANGING: {
            WINDOWPOS *lage = (WINDOWPOS *)l;
            if (z.eigene_aenderung) break;
            if (MIT_RAHMEN) break;
            if (lage->x == -32000 || IsIconic(fenster)) break;
            lage->x = z.schirm.left;
            lage->y = z.schirm.top;
            lage->cx = z.schirm.right - z.schirm.left;
            lage->cy = z.schirm.bottom - z.schirm.top;
            break;
        }
        case WM_STYLECHANGING:
            if ((int)w == GWL_STYLE) {
                STYLESTRUCT *s = (STYLESTRUCT *)l;
                if (!z.eigene_aenderung) z.stil_spiel = s->styleNew;
#ifdef SPIEL_SYBERIA2
                s->styleNew &= ~WS_CHILD;
#endif
                s->styleNew = MIT_RAHMEN ? rahmen_stil(s->styleNew, s->styleOld) : randloser_stil(s->styleNew);
            }
            break;
        }
    }
    if (fenster == z.fenster && (z.aktiv || z.eigene_aenderung) && nur_vom_umwandeln(meldung) && spiel_ohne_fenstermeldungen())
        return unicode ? DefWindowProcW(fenster, meldung, w, l) : DefWindowProcA(fenster, meldung, w, l);
    if (meldung == WM_NCDESTROY && fenster == z.fenster) memset(&z, 0, sizeof(z));

    return unicode ? CallWindowProcW(alt, fenster, meldung, w, l) : CallWindowProcA(alt, fenster, meldung, w, l);
}

static void proc_setzen(WNDPROC proc)
{
    if (z.unicode) z.alt_proc = (WNDPROC)SetWindowLongPtrW(z.fenster, GWLP_WNDPROC, (LONG_PTR)proc);
    else z.alt_proc = (WNDPROC)SetWindowLongPtrA(z.fenster, GWLP_WNDPROC, (LONG_PTR)proc);
}

static HWND bild_anlegen(void)
{
    static BOOL angemeldet;
    if (!angemeldet) {
        WNDCLASSA art;
        memset(&art, 0, sizeof(art));
        art.lpfnWndProc = DefWindowProcA;
        art.hInstance = eigene_dll;
        art.lpszClassName = "dxwnd_alternative_bild";
        RegisterClassA(&art);
        angemeldet = TRUE;
    }
    return CreateWindowExA(WS_EX_NOPARENTNOTIFY, "dxwnd_alternative_bild", "", WS_CHILD | WS_VISIBLE | WS_DISABLED,
                           0, 0, 1, 1, z.fenster, NULL, eigene_dll, NULL);
}

static void vollbild_aus(void)
{
    if (!z.aktiv) return;
    entparken();
    zeiger_zeigen(FALSE);
    z.aktiv = FALSE;
    maus_halten();
    if (z.bild) DestroyWindow(z.bild);
    z.bild = NULL;
    z.eigene_aenderung = TRUE;
    SetWindowLongA(z.fenster, GWL_STYLE, z.alt_stil | (GetWindowLongA(z.fenster, GWL_STYLE) & WS_VISIBLE));
    SetWindowLongA(z.fenster, GWL_EXSTYLE, z.alt_exstil & ~WS_EX_TOPMOST);
    if (z.alt_menue) SetMenu(z.fenster, z.alt_menue);
    SetWindowPos(z.fenster, HWND_NOTOPMOST, z.alt_lage.left, z.alt_lage.top, z.alt_lage.right - z.alt_lage.left,
                 z.alt_lage.bottom - z.alt_lage.top, SWP_FRAMECHANGED);
    z.eigene_aenderung = FALSE;
    eingabe_anpassen();
}

static void umbiegen(void);
#ifdef SPIEL_METRO
static void metro_bild_richten(void);
#endif
#ifdef MIT_ANZEIGEN
static void contracts_bild_richten(void);
#endif
#ifdef SPIEL_CODENAME
static void cn_bild_richten(void);
#endif
#ifdef MIT_HITMAN
static BOOL contracts_maus_lesen(POINT *p);
static BOOL contracts_maus_setzen(int x, int y);
#endif
#ifdef SPIEL_FEAR
static BOOL fear_gesetzt(void);
#endif

static BOOL vollbild_an(HWND fenster, HMONITOR monitor, int breite, int hoehe)
{
    MONITORINFO info;
    BOOL neu;

    info.cbSize = sizeof(info);
    if (breite <= 0 || hoehe <= 0 || !IsWindow(fenster) || !GetMonitorInfoA(monitor, &info)) return FALSE;

    if (z.fenster != fenster) {
        vollbild_aus();
        memset(&z, 0, sizeof(z));
        z.fenster = fenster;
        z.unicode = IsWindowUnicode(fenster);
        proc_setzen(fenster_proc);
    }
    neu = !z.aktiv;
    if (neu) {
        z.alt_stil = z.stil_spiel = GetWindowLongA(fenster, GWL_STYLE);
        z.alt_exstil = GetWindowLongA(fenster, GWL_EXSTYLE);
        z.alt_menue = GetMenu(fenster);
        GetWindowRect(fenster, &z.alt_lage);
    }
    if (MIT_RAHMEN && !neu) {
        RECT r;
        GetClientRect(fenster, &r);
        neu = (z.breite != breite || z.hoehe != hoehe) && r.right == z.gelegt_b && r.bottom == z.gelegt_h;
    }
    z.breite = breite;
    z.hoehe = hoehe;
    z.maus_gesetzt = FALSE;
    if (!MIT_RAHMEN) z.schirm = info.rcMonitor;
    z.aktiv = TRUE;

    z.eigene_aenderung = TRUE;
    if (IsIconic(fenster) || (MIT_RAHMEN && neu && IsZoomed(fenster))) ShowWindow(fenster, SW_RESTORE);
    if (GetMenu(fenster)) SetMenu(fenster, NULL);
    if (MIT_RAHMEN) SetWindowLongA(fenster, GWL_STYLE, rahmen_stil(GetWindowLongA(fenster, GWL_STYLE), GetWindowLongA(fenster, GWL_STYLE)));
    else SetWindowLongA(fenster, GWL_STYLE, randloser_stil(GetWindowLongA(fenster, GWL_STYLE)));
    SetWindowLongA(fenster, GWL_EXSTYLE, GetWindowLongA(fenster, GWL_EXSTYLE) & ~(WS_EX_CLIENTEDGE | WS_EX_WINDOWEDGE | WS_EX_DLGMODALFRAME));
    if (!MIT_RAHMEN)
        SetWindowPos(fenster, HWND_NOTOPMOST, z.schirm.left, z.schirm.top, z.schirm.right - z.schirm.left,
                     z.schirm.bottom - z.schirm.top, SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    else if (neu) mit_rahmen_hinlegen(&info.rcWork);
    z.eigene_aenderung = FALSE;
    if (MIT_RAHMEN) innenflaeche_lesen();

    if (!z.bild || !IsWindow(z.bild)) z.bild = bild_anlegen();
    if (!z.bild) {
        vollbild_aus();
        return FALSE;
    }
    umbiegen();
    eingabe_umbiegen();
    eingabe_anpassen();
    parken_vorbereiten(GetWindowThreadProcessId(fenster, NULL));
    bild_einpassen();
    ClipCursor(NULL);
    InvalidateRect(fenster, NULL, TRUE);
    metro_bild_richten();
    contracts_bild_richten();
#ifdef SPIEL_CODENAME
    cn_bild_richten();
#endif
    return TRUE;
}

static BOOL WINAPI neu_GetCursorPos(POINT *p)
{
    BOOL ok;
    if (contracts_maus_lesen(p)) return TRUE;
    ok = park_maus(p) || GetCursorPos(p);
    if (ok && z.aktiv) zu_spiel(p);
    return ok;
}

static BOOL WINAPI neu_GetCursorInfo(CURSORINFO *info)
{
    BOOL ok = GetCursorInfo(info);
    if (ok) park_maus(&info->ptScreenPos);
    if (ok && z.aktiv) zu_spiel(&info->ptScreenPos);
    return ok;
}

static BOOL WINAPI neu_SetCursorPos(int x, int y)
{
    POINT p;
    if (contracts_maus_setzen(x, y)) return TRUE;
    if (!z.aktiv) return SetCursorPos(x, y);
    if (!park.fenster && !im_vordergrund()) return TRUE;
    p.x = x;
    p.y = y;
    z.maus_spiel = p;
    zu_schirm(&p);
    z.maus_schirm = p;
    z.maus_gesetzt = TRUE;
    if (park.fenster) {
        park.maus = p;
        return TRUE;
    }
    return SetCursorPos(p.x, p.y);
}

static BOOL WINAPI neu_ClipCursor(const RECT *r)
{
    return z.aktiv ? TRUE : ClipCursor(r);
}

static BOOL spielgroesse(RECT *r)
{
    SetRect(r, 0, 0, z.breite, z.hoehe);
    return TRUE;
}

static BOOL WINAPI neu_GetClientRect(HWND h, RECT *r)
{
    return z.aktiv && SPIELFENSTER(h) && r ? spielgroesse(r) : GetClientRect(h, r);
}

static BOOL WINAPI neu_GetWindowRect(HWND h, RECT *r)
{
    return z.aktiv && SPIELFENSTER(h) && r ? spielgroesse(r) : GetWindowRect(h, r);
}

static BOOL WINAPI neu_ScreenToClient(HWND h, POINT *p)
{
    return z.aktiv && SPIELFENSTER(h) ? TRUE : ScreenToClient(h, p);
}

static BOOL WINAPI neu_ClientToScreen(HWND h, POINT *p)
{
    return z.aktiv && SPIELFENSTER(h) ? TRUE : ClientToScreen(h, p);
}

static BOOL lage_gehoert_nutzer(HWND h)
{
    return z.aktiv && MIT_RAHMEN && h == z.fenster;
}

static BOOL WINAPI neu_SetWindowPos(HWND h, HWND nach, int x, int y, int b, int hoch, UINT f)
{
    if (z.aktiv && h == z.fenster && nach == HWND_TOPMOST) f |= SWP_NOZORDER;
#ifdef MIT_SYBERIA
    if (syberia_lage(h, x, y, b, hoch)) f |= SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER;
#endif
    return SetWindowPos(h, nach, x, y, b, hoch, lage_gehoert_nutzer(h) ? f | SWP_NOMOVE | SWP_NOSIZE : f);
}

static BOOL WINAPI neu_MoveWindow(HWND h, int x, int y, int b, int hoch, BOOL malen)
{
#ifdef MIT_SYBERIA
    BOOL ok = syberia_lage(h, x, y, b, hoch) || lage_gehoert_nutzer(h) ? TRUE : MoveWindow(h, x, y, b, hoch, malen);
#else
    BOOL ok = lage_gehoert_nutzer(h) ? TRUE : MoveWindow(h, x, y, b, hoch, malen);
#endif
#ifdef SPIEL_BLOODMONEY
    if (z.aktiv && h == z.fenster && ist_blood_money() && (b != z.breite || hoch != z.hoehe)) {
        if (z.unicode) CallWindowProcW(z.alt_proc, h, WM_SIZE, SIZE_RESTORED, MAKELPARAM(b, hoch));
        else CallWindowProcA(z.alt_proc, h, WM_SIZE, SIZE_RESTORED, MAKELPARAM(b, hoch));
    }
#endif
    return ok;
}

static BOOL WINAPI neu_SetWindowPlacement(HWND h, const WINDOWPLACEMENT *lage)
{
#ifdef SPIEL_ABSOLUTION
    if (z.aktiv && h == z.fenster) return TRUE;
#endif
    return lage_gehoert_nutzer(h) ? TRUE : SetWindowPlacement(h, lage);
}

static BOOL WINAPI neu_ShowWindow(HWND h, int art)
{
    if (art == SW_MINIMIZE && spiel_schaltet_selbst()) return TRUE;
#ifdef SPIEL_ABSOLUTION
    if (art == SW_SHOWMINIMIZED && z.aktiv && h == z.fenster) return TRUE;
#endif
    return ShowWindow(h, lage_gehoert_nutzer(h) && art == SW_SHOWMAXIMIZED ? SW_SHOW : art);
}

static BOOL WINAPI neu_GetWindowPlacement(HWND h, WINDOWPLACEMENT *lage)
{
    BOOL ok = GetWindowPlacement(h, lage);
    if (ok && z.aktiv && SPIELFENSTER(h)) spielgroesse(&lage->rcNormalPosition);
    return ok;
}

static BOOL WINAPI neu_GetWindowInfo(HWND h, WINDOWINFO *info)
{
    BOOL ok = GetWindowInfo(h, info);
    if (ok && z.aktiv && SPIELFENSTER(h)) {
        spielgroesse(&info->rcWindow);
        spielgroesse(&info->rcClient);
    }
    return ok;
}

static LONG stil_fuer_spiel(HWND h, int stelle, LONG echt)
{
    LONG sichtbar = WS_VISIBLE | WS_MINIMIZE | WS_DISABLED;
    if (!z.aktiv || h != z.fenster || stelle != GWL_STYLE || !spiel_ohne_fenstermeldungen()) return echt;
    return (randloser_stil(z.stil_spiel) & ~sichtbar) | (echt & sichtbar);
}

static LONG WINAPI neu_GetWindowLongA(HWND h, int stelle)
{
    return stil_fuer_spiel(h, stelle, GetWindowLongA(h, stelle));
}

static LONG WINAPI neu_GetWindowLongW(HWND h, int stelle)
{
    return stil_fuer_spiel(h, stelle, GetWindowLongW(h, stelle));
}

#ifdef _WIN64
static LONG_PTR WINAPI neu_GetWindowLongPtrA(HWND h, int stelle)
{
    return stelle == GWL_STYLE ? neu_GetWindowLongA(h, stelle) : GetWindowLongPtrA(h, stelle);
}

static LONG_PTR WINAPI neu_GetWindowLongPtrW(HWND h, int stelle)
{
    return stelle == GWL_STYLE ? neu_GetWindowLongW(h, stelle) : GetWindowLongPtrW(h, stelle);
}
#endif

static BOOL ist_schirm(HWND h)
{
    return !h || SPIELFENSTER(h) || GetClassLongA(h, GCW_ATOM) == 32769;
}

static int WINAPI neu_MapWindowPoints(HWND von, HWND nach, POINT *p, UINT anzahl)
{
    return z.aktiv && ist_schirm(von) && ist_schirm(nach) ? 0 : MapWindowPoints(von, nach, p, anzahl);
}

static BOOL WINAPI neu_GetDCOrgEx(HDC dc, POINT *p)
{
    BOOL ok = GetDCOrgEx(dc, p);
    if (ok && z.aktiv && WindowFromDC(dc) == z.fenster) p->x = p->y = 0;
    return ok;
}

static int WINAPI neu_GetRandomRgn(HDC dc, HRGN region, int art)
{
    int ok = GetRandomRgn(dc, region, art);
    if (ok == 1 && z.aktiv && WindowFromDC(dc) == z.fenster) OffsetRgn(region, -z.schirm.left, -z.schirm.top);
    return ok;
}

static int WINAPI neu_GetSystemMetrics(int stelle)
{
    if (z.aktiv && (stelle == SM_CXSCREEN || stelle == SM_CXFULLSCREEN)) return z.breite;
    if (z.aktiv && (stelle == SM_CYSCREEN || stelle == SM_CYFULLSCREEN)) return z.hoehe;
    return GetSystemMetrics(stelle);
}

#define NICHT_UMSTELLEN (z.aktiv || spiel_schaltet_selbst())

static LONG WINAPI neu_ChangeDisplaySettingsA(DEVMODEA *m, DWORD f)
{
    return NICHT_UMSTELLEN ? DISP_CHANGE_SUCCESSFUL : ChangeDisplaySettingsA(m, f);
}

static LONG WINAPI neu_ChangeDisplaySettingsW(DEVMODEW *m, DWORD f)
{
    return NICHT_UMSTELLEN ? DISP_CHANGE_SUCCESSFUL : ChangeDisplaySettingsW(m, f);
}

static LONG WINAPI neu_ChangeDisplaySettingsExA(LPCSTR g, DEVMODEA *m, HWND h, DWORD f, void *p)
{
    return NICHT_UMSTELLEN ? DISP_CHANGE_SUCCESSFUL : ChangeDisplaySettingsExA(g, m, h, f, p);
}

static LONG WINAPI neu_ChangeDisplaySettingsExW(LPCWSTR g, DEVMODEW *m, HWND h, DWORD f, void *p)
{
    return NICHT_UMSTELLEN ? DISP_CHANGE_SUCCESSFUL : ChangeDisplaySettingsExW(g, m, h, f, p);
}

#ifdef SPIEL_ABSOLUTION
static int WINAPI neu_ShowCursor(BOOL zeigen);
static void WINAPI neu_mouse_event(DWORD f, DWORD x, DWORD y, DWORD daten, ULONG_PTR dazu);
static DWORD WINAPI neu_XInputGetState(DWORD nummer, void *stand);
static int WINAPI neu_BinkWait(void *film);
#endif

static Ersatz ersatz[] = {
    { "user32.dll", "GetCursorPos", neu_GetCursorPos },
    { "user32.dll", "GetCursorInfo", neu_GetCursorInfo },
    { "user32.dll", "SetCursorPos", neu_SetCursorPos },
    { "user32.dll", "ClipCursor", neu_ClipCursor },
    { "user32.dll", "GetClientRect", neu_GetClientRect },
    { "user32.dll", "GetWindowRect", neu_GetWindowRect },
    { "user32.dll", "ScreenToClient", neu_ScreenToClient },
    { "user32.dll", "ClientToScreen", neu_ClientToScreen },
    { "user32.dll", "GetWindowPlacement", neu_GetWindowPlacement },
    { "user32.dll", "GetWindowInfo", neu_GetWindowInfo },
    { "user32.dll", "GetWindowLongA", neu_GetWindowLongA },
    { "user32.dll", "GetWindowLongW", neu_GetWindowLongW },
#ifdef _WIN64
    { "user32.dll", "GetWindowLongPtrA", neu_GetWindowLongPtrA },
    { "user32.dll", "GetWindowLongPtrW", neu_GetWindowLongPtrW },
#endif
    { "user32.dll", "MapWindowPoints", neu_MapWindowPoints },
    { "gdi32.dll", "GetDCOrgEx", neu_GetDCOrgEx },
    { "gdi32.dll", "GetRandomRgn", neu_GetRandomRgn },
    { "user32.dll", "SetWindowPos", neu_SetWindowPos },
    { "user32.dll", "MoveWindow", neu_MoveWindow },
    { "user32.dll", "SetWindowPlacement", neu_SetWindowPlacement },
    { "user32.dll", "ShowWindow", neu_ShowWindow },
    { "user32.dll", "GetSystemMetrics", neu_GetSystemMetrics },
    { "user32.dll", "ChangeDisplaySettingsA", neu_ChangeDisplaySettingsA },
    { "user32.dll", "ChangeDisplaySettingsW", neu_ChangeDisplaySettingsW },
    { "user32.dll", "ChangeDisplaySettingsExA", neu_ChangeDisplaySettingsExA },
    { "user32.dll", "ChangeDisplaySettingsExW", neu_ChangeDisplaySettingsExW },
    { "kernel32.dll", "GetProcAddress", neu_GetProcAddress },
    PARKEN_ERSATZ,
#ifdef MIT_SYBERIA
    { "user32.dll", "SetParent", neu_SetParent },
#endif
#ifdef SPIEL_SYBERIA2
    { "binkw32.dll", "_BinkSetSoundTrack@8", s2_BinkSetSoundTrack },
#endif
#ifdef SPIEL_RISEN1
    { "winmm.dll", "waveOutSetVolume", neu_waveOutSetVolume },
#endif
#ifdef SPIEL_ABSOLUTION
    { "user32.dll", "ShowCursor", neu_ShowCursor },
    { "user32.dll", "mouse_event", neu_mouse_event },
    { "xinput9_1_0.dll", "XInputGetState", neu_XInputGetState },
    { "binkw32.dll", "_BinkWait@4", neu_BinkWait },
#endif
};

static void umbiegen(void)
{
#ifdef SPIEL_RISEN1
    spiel_umbiegen(ersatz, ANZAHL(ersatz) - !spiel_zu_leise());
#else
    spiel_umbiegen(ersatz, ANZAHL(ersatz));
#endif
}

static struct { void **tabelle; int stelle; void *alt; } originale[512];
static int anzahl_originale;

static int platz(void **tabelle, int stelle)
{
    int i;
    for (i = 0; i < anzahl_originale; i++)
        if (originale[i].tabelle == tabelle && originale[i].stelle == stelle) return i;
    return -1;
}

static void *original(void *objekt, int stelle)
{
    int i = platz(*(void ***)objekt, stelle);
    return i < 0 ? NULL : originale[i].alt;
}

static void methode_tauschen(void *objekt, int stelle, void *neu, BOOL frisch)
{
    void **tabelle = *(void ***)objekt;
    int i = platz(tabelle, stelle);

    if (tabelle[stelle] == neu || (i >= 0 && !frisch)) return;
    if (i < 0) {
        if (anzahl_originale == ANZAHL(originale)) return;
        i = anzahl_originale++;
    }
    originale[i].tabelle = tabelle;
    originale[i].stelle = stelle;
    originale[i].alt = tabelle[stelle];
    zeiger_tauschen(&tabelle[stelle], neu);
}

#ifdef SPIEL_FEAR
static void fear_geraete(void *di);
#endif
#include "eingabe.h"
#ifdef MIT_EXE
#include "exe.h"
#endif
#ifdef MIT_FESTHALTEN
#include "festhalten.h"
#endif
#ifdef SPIEL_DARKSECTOR
#include "breitbild.h"
#include "netz.h"
#endif
#ifdef SPIEL_LEGO
#include "bildform.h"
#include "suche.h"
#endif
#ifdef SPIEL_LEGOBATMAN
#include "suche.h"
#include "legobatman.h"
#endif
#ifdef SPIEL_RISEN1
#include "risen1.h"
#ifndef _WIN64
#include "speicher.h"
#endif
#endif
#ifdef SPIEL_RISEN2
#include "maus.h"
#endif
#ifdef SPIEL_RISEN3
#include "risen3.h"
#endif
#ifdef SPIEL_METRO
#include "metro.h"
#endif
#ifdef SPIEL_ABSOLUTION
#include "suche.h"
#include "absolution.h"
#endif
#ifdef MIT_ANZEIGEN
#include "contracts.h"
#include "anzeigen.h"
#endif
#ifdef MIT_HITMAN
#include "contracts_maus.h"
#include "contracts_pad.h"
#endif
#ifdef MIT_GLACIER
#include "hitman.h"
#include "schrift.h"
#endif
#ifdef SPIEL_HITMAN2
#include "hitman2.h"
#include "hitman2_pad.h"
#endif
#ifdef SPIEL_CODENAME
#include "codename_bild.h"
#include "codename.h"
#endif
#ifdef MIT_SYBERIA
#include "syberia.h"
#endif
#ifdef SPIEL_FEAR
#include "fear_datei.h"
#include "fear_ui.h"
#include "fear_kreuz.h"
#include "fear.h"
#endif
#ifdef SPIEL_FEAR2
#include "fear2.h"
#endif
#ifdef SPIEL_MAFIA
#include "mafia.h"
#endif
#ifdef MIT_FILTER
#include "filter.h"
#endif
#ifdef SPIEL_BLOODMONEY
#include "blood_money.h"
#include "blood_schrift.h"
#include "blood_bilder.h"
#include "blood_pad.h"
#include "blood_anzeigen.h"
#include "blood_intro.h"
#endif

static void maus_halten(void)
{
    maus_halten_eins();
    maus_halten_zwei();
    maus_halten_drei();
    maus_halten_metro();
    maus_halten_contracts();
    maus_halten_hitman2();
    maus_halten_blood();
    maus_halten_absolution();
    maus_halten_codename();
    maus_halten_fear();
    maus_halten_fear2();
    maus_halten_mafia();
}

typedef D3DPRESENT_PARAMETERS PP;
typedef HRESULT (WINAPI *CreateDevice_t)(void *, UINT, DWORD, HWND, DWORD, PP *, void **);
typedef HRESULT (WINAPI *CreateDeviceEx_t)(void *, UINT, DWORD, HWND, DWORD, PP *, void *, void **);
typedef HMONITOR (WINAPI *GetAdapterMonitor_t)(void *, UINT);
typedef HRESULT (WINAPI *GetAdapterDisplayMode_t)(void *, UINT, D3DDISPLAYMODE *);
typedef HRESULT (WINAPI *GetCreationParameters_t)(void *, D3DDEVICE_CREATION_PARAMETERS *);
typedef HRESULT (WINAPI *Reset_t)(void *, PP *);
typedef HRESULT (WINAPI *ResetEx_t)(void *, PP *, void *);
typedef HRESULT (WINAPI *Present_t)(void *, const RECT *, const RECT *, HWND, const void *);
typedef HRESULT (WINAPI *PresentEx_t)(void *, const RECT *, const RECT *, HWND, const void *, DWORD);
typedef void (WINAPI *SetCursorPosition_t)(void *, int, int, DWORD);

static DWORD innen;

static void auf_fenster_umschreiben(PP *pp)
{
    pp->Windowed = TRUE;
    pp->hDeviceWindow = z.bild;
    pp->FullScreen_RefreshRateInHz = 0;
    if (pp->BackBufferFormat == D3DFMT_A2R10G10B10) pp->BackBufferFormat = D3DFMT_A8R8G8B8;
    if (pp->SwapEffect > D3DSWAPEFFECT_COPY) pp->SwapEffect = D3DSWAPEFFECT_DISCARD;
    z.ausschnitte = pp->SwapEffect == D3DSWAPEFFECT_COPY;
    if (pp->PresentationInterval == 2 || pp->PresentationInterval == 4 || pp->PresentationInterval == 8 || ((ist_contracts() || ist_hitman2()) && GEBREMST))
        pp->PresentationInterval = D3DPRESENT_INTERVAL_ONE;
#ifdef SPIEL_SYBERIA2
    s2_kanten(pp);
#endif
}

static BOOL anderes_format_versuchen(HRESULT hr, PP *pp)
{
#ifdef SPIEL_SYBERIA2
    if (s2_ohne_kanten(pp)) return TRUE;
#endif
    if ((hr != D3DERR_INVALIDCALL && hr != D3DERR_NOTAVAILABLE) || pp->BackBufferFormat == D3DFMT_X8R8G8B8) return FALSE;
    pp->BackBufferFormat = D3DFMT_X8R8G8B8;
    return TRUE;
}

#ifdef MIT_ANZEIGEN
#define einblendung(an) gr.pause += (an) ? 1 : -1
#endif

static void angaben_zurueck(PP *pp, const PP *wunsch)
{
    UINT puffer = pp->BackBufferCount;
    *pp = *wunsch;
    pp->BackBufferCount = puffer;
}

static HRESULT WINAPI neu_Reset(void *dev, PP *pp);
static HRESULT WINAPI neu_ResetEx(void *dev, PP *pp, void *modus);
static HRESULT WINAPI neu_Present(void *dev, const RECT *von, const RECT *nach, HWND ziel, const void *teil);
static HRESULT WINAPI neu_PresentEx(void *dev, const RECT *von, const RECT *nach, HWND ziel, const void *teil, DWORD f);
static HRESULT WINAPI neu_GetDisplayMode(void *dev, UINT kette, D3DDISPLAYMODE *m);
static void WINAPI neu_SetCursorPosition(void *dev, int x, int y, DWORD f);

#ifdef SPIEL_BLOODMONEY
static HRESULT WINAPI neu_GetSwapChain(void *dev, UINT nummer, void **ziel);
#endif
static HRESULT WINAPI neu_BeginStateBlock(void *dev);
static HRESULT WINAPI neu_EndStateBlock(void *dev, void **block);

enum { IMMER, NUR_EX, NUR_CONTRACTS, NUR_GROESSER, NUR_BEIDE, NUR_SCHRIFT, NUR_BLOOD, NUR_BLOOD_GROESSER, NUR_FEAR_GROESSER };

static const struct { int stelle; void *neu; int wann; } geraet_ersatz[] = {
    { DEV_GetDisplayMode, neu_GetDisplayMode, IMMER },
    { DEV_SetCursorPosition, neu_SetCursorPosition, IMMER },
    { DEV_Reset, neu_Reset, IMMER },
    { DEV_Present, neu_Present, IMMER },
    { DEV_BeginStateBlock, neu_BeginStateBlock, IMMER },
    { DEV_EndStateBlock, neu_EndStateBlock, IMMER },
    { DEV_PresentEx, neu_PresentEx, NUR_EX },
    { DEV_ResetEx, neu_ResetEx, NUR_EX },
#ifdef MIT_FILTER
    { DEV_SetzenSampler, fi_SetSamplerState, IMMER },
#endif
#ifdef SPIEL_FEAR
    { DEV_DrawIndexedPrimitive, fk_DrawIndexedPrimitive, NUR_FEAR_GROESSER },
#endif
#ifdef SPIEL_SYBERIA2
    { DEV_GetRenderTargetData, s2_GetRenderTargetData, IMMER },
    { DEV_UpdateSurface, s2_UpdateSurface, IMMER },
#endif
#ifdef MIT_ANZEIGEN
    { DEV_CreateTexture, neu_CreateTexture, NUR_BEIDE },
    { DEV_SetTransform, neu_SetTransform, NUR_CONTRACTS },
    { DEV_DrawPrimitive, neu_DrawPrimitive, NUR_BEIDE },
    { DEV_DrawIndexedPrimitive, neu_DrawIndexedPrimitive, NUR_BEIDE },
    { DEV_DrawPrimitiveUP, neu_DrawPrimitiveUP, NUR_BEIDE },
    { DEV_DrawIndexedPrimitiveUP, neu_DrawIndexedPrimitiveUP, NUR_BEIDE },
    { DEV_AddRef, neu_AddRef, NUR_GROESSER },
    { DEV_Release, neu_Release, NUR_GROESSER },
    { DEV_CreateRenderTarget, neu_CreateRenderTarget, NUR_GROESSER },
    { DEV_CreateDepthStencilSurface, neu_CreateDepthStencilSurface, NUR_GROESSER },
    { DEV_UpdateSurface, neu_UpdateSurface, NUR_GROESSER },
    { DEV_StretchRect, neu_StretchRect, NUR_GROESSER },
    { DEV_Clear, neu_Clear, NUR_GROESSER },
    { DEV_SetViewport, neu_SetViewport, NUR_GROESSER },
    { DEV_GetViewport, neu_GetViewport, NUR_GROESSER },
#endif
#ifdef SPIEL_HITMAN2
    { DEV_SetTexture, neu_SetTexture, NUR_SCHRIFT },
#endif
#ifdef SPIEL_BLOODMONEY
    { DEV_SetScissorRect, neu_SetScissorRect, NUR_BLOOD_GROESSER },
    { DEV_GetSwapChain, neu_GetSwapChain, NUR_BLOOD },
    { DEV_SetTexture, blood_SetTexture, NUR_BLOOD },
#endif
};

static BOOL geraet_ex(void *dev)
{
    static const GUID fassung_ex = { 0xB18B10CE, 0x2649, 0x405A, { 0x87, 0x0F, 0x95, 0xF7, 0x77, 0xD4, 0x31, 0x3A } };
    typedef HRESULT (WINAPI *QueryInterface_t)(void *, const GUID *, void **);
    typedef ULONG (WINAPI *Release_t)(void *);
    void *ex = NULL;
    if (FAILED(((QueryInterface_t)METHODE(dev, 0))(dev, &fassung_ex, &ex)) || !ex) return FALSE;
    ((Release_t)METHODE(ex, DEV_Release))(ex);
    return TRUE;
}

static BOOL geraet_gilt(int i, BOOL ex)
{
    switch (geraet_ersatz[i].wann) {
    case NUR_EX: return ex;
    case NUR_CONTRACTS: return ist_contracts();
#ifdef SPIEL_FEAR
    case NUR_FEAR_GROESSER: return GROESSER && fear_teil();
#endif
#ifdef MIT_ANZEIGEN
    case NUR_GROESSER: return gr.kb;
    case NUR_BEIDE: return gr.kb || ist_contracts();
    case NUR_SCHRIFT: return gr.kb && ist_hitman2();
    case NUR_BLOOD: return ist_blood_money();
    case NUR_BLOOD_GROESSER: return gr.kb && ist_blood_money();
#endif
    }
    return TRUE;
}

static void geraet_umbiegen(void *dev)
{
    BOOL ex = geraet_ex(dev);
    int i;
    for (i = 0; i < ANZAHL(geraet_ersatz); i++) if (geraet_gilt(i, ex)) methode_tauschen(dev, geraet_ersatz[i].stelle, geraet_ersatz[i].neu, TRUE);
}

static HRESULT state_block(void *dev, void **block, BOOL ende)
{
    typedef HRESULT (WINAPI *Begin_t)(void *);
    typedef HRESULT (WINAPI *End_t)(void *, void **);
    void *alt = original(dev, ende ? DEV_EndStateBlock : DEV_BeginStateBlock);
    void *vorher[ANZAHL(geraet_ersatz)];
    BOOL ex = geraet_ex(dev);
    HRESULT hr;
    int i;

    for (i = 0; i < ANZAHL(geraet_ersatz); i++) if (geraet_gilt(i, ex)) vorher[i] = METHODE(dev, geraet_ersatz[i].stelle);
    hr = ende ? ((End_t)alt)(dev, block) : ((Begin_t)alt)(dev);
    for (i = 0; i < ANZAHL(geraet_ersatz); i++)
        if (geraet_gilt(i, ex) && METHODE(dev, geraet_ersatz[i].stelle) != vorher[i])
            methode_tauschen(dev, geraet_ersatz[i].stelle, geraet_ersatz[i].neu, TRUE);
#ifdef MIT_FILTER
    if (SUCCEEDED(hr)) fi.aufzeichnen = !ende;
#endif
    return hr;
}

static HRESULT WINAPI neu_BeginStateBlock(void *dev)
{
    return state_block(dev, NULL, FALSE);
}

static HRESULT WINAPI neu_EndStateBlock(void *dev, void **block)
{
    return state_block(dev, block, TRUE);
}

static HRESULT geraet_anlegen(void *d3d, UINT adapter, DWORD art, HWND fokus, DWORD verhalten, PP *pp, void *modus, void **dev, BOOL ex)
{
    void *alt = original(d3d, ex ? D3D_CreateDeviceEx : D3D_CreateDevice);
    HWND fenster = pp && pp->hDeviceWindow ? pp->hDeviceWindow : fokus;
    BOOL vorher = z.aktiv, umgeschrieben = FALSE;
    DWORD davor = innen;
    PP wunsch;
    HRESULT hr;

    if (pp && !pp->Windowed) {
        bildform_voreinstellen(pp->BackBufferWidth, pp->BackBufferHeight);
        anzeigen_anlegen(pp->BackBufferWidth, pp->BackBufferHeight);
    }
#ifdef MIT_ANZEIGEN
    if (gr.kb || ist_contracts()) verhalten &= ~0x10;
#endif
    if (pp) wunsch = *pp;
#ifdef SPIEL_MAFIA
    if (innen != GetCurrentThreadId() && pp && art != D3DDEVTYPE_NULLREF) mf_uebernehmen(pp, fenster);
#endif
    if (innen != GetCurrentThreadId() && pp && !pp->Windowed && art != D3DDEVTYPE_NULLREF) {
#ifdef SPIEL_SYBERIA2
        fenster = s2_hauptfenster(fenster, fokus);
        s2_stufe_waehlen(d3d, adapter, art, pp);
#endif
        HMONITOR monitor = ((GetAdapterMonitor_t)METHODE(d3d, D3D_GetAdapterMonitor))(d3d, adapter);
        if (vollbild_an(fenster, monitor, pp->BackBufferWidth, pp->BackBufferHeight)) {
            auf_fenster_umschreiben(pp);
            anzeigen_puffer(&pp->BackBufferWidth, &pp->BackBufferHeight);
            modus = NULL;
            umgeschrieben = TRUE;
        }
    }

    innen = GetCurrentThreadId();
    do {
        hr = ex ? ((CreateDeviceEx_t)alt)(d3d, adapter, art, fokus, verhalten, pp, modus, dev)
                : ((CreateDevice_t)alt)(d3d, adapter, art, fokus, verhalten, pp, dev);
    } while (umgeschrieben && FAILED(hr) && anderes_format_versuchen(hr, pp));
    innen = davor;

    if (umgeschrieben) {
        angaben_zurueck(pp, &wunsch);
        if (FAILED(hr) && !vorher) vollbild_aus();
    }
    if (SUCCEEDED(hr) && dev && *dev) geraet_umbiegen(*dev);
#ifdef MIT_FILTER
    if (SUCCEEDED(hr) && dev && *dev) fi_geraet(*dev);
#endif
    if (SUCCEEDED(hr) && dev && *dev) {
        contracts_geraet(*dev);
        anzeigen_geraet(*dev);
    }
    return hr;
}

static HRESULT WINAPI neu_CreateDevice(void *d3d, UINT adapter, DWORD art, HWND fokus, DWORD verhalten, PP *pp, void **dev)
{
    return geraet_anlegen(d3d, adapter, art, fokus, verhalten, pp, NULL, dev, FALSE);
}

static HRESULT WINAPI neu_CreateDeviceEx(void *d3d, UINT adapter, DWORD art, HWND fokus, DWORD verhalten, PP *pp, void *modus, void **dev)
{
    return geraet_anlegen(d3d, adapter, art, fokus, verhalten, pp, modus, dev, TRUE);
}

static HRESULT zuruecksetzen(void *dev, PP *pp, void *modus, BOOL ex)
{
    void *alt = original(dev, ex ? DEV_ResetEx : DEV_Reset);
    BOOL umgeschrieben = FALSE;
    DWORD davor = innen;
    PP wunsch;
    HRESULT hr;
#ifdef SPIEL_BLOODMONEY
    void *textur = METHODE(dev, DEV_SetTexture);
#endif
#ifdef MIT_FILTER
    void *sampler = METHODE(dev, DEV_SetzenSampler);
#endif

    if (pp) wunsch = *pp;
#ifdef SPIEL_MAFIA
    if (innen != GetCurrentThreadId() && pp && z.aktiv) mf_uebernehmen(pp, z.fenster);
#endif
    if (innen != GetCurrentThreadId() && pp) {
        if (pp->Windowed) vollbild_aus();
        else {
            D3DDEVICE_CREATION_PARAMETERS angaben;
            HWND fenster = pp->hDeviceWindow;
            BOOL anders;
            if (ist_blood_money()) anzeigen_anlegen(pp->BackBufferWidth, pp->BackBufferHeight);
#ifdef SPIEL_CODENAME
            anzeigen_anlegen(pp->BackBufferWidth, pp->BackBufferHeight);
#endif
            anders = z.aktiv && (z.breite != pp->BackBufferWidth || z.hoehe != pp->BackBufferHeight);
            memset(&angaben, 0, sizeof(angaben));
            ((GetCreationParameters_t)METHODE(dev, DEV_GetCreationParameters))(dev, &angaben);
            if (!fenster) fenster = z.aktiv ? z.fenster : angaben.hFocusWindow;
#ifdef SPIEL_SYBERIA2
            fenster = s2_hauptfenster(fenster, angaben.hFocusWindow);
#endif
            if (vollbild_an(fenster, MonitorFromWindow(fenster, MONITOR_DEFAULTTONEAREST), pp->BackBufferWidth, pp->BackBufferHeight)) {
                auf_fenster_umschreiben(pp);
                anzeigen_puffer(&pp->BackBufferWidth, &pp->BackBufferHeight);
                modus = NULL;
                umgeschrieben = TRUE;
                if (anders) z.neue_groesse = TRUE;
            }
        }
    }

    innen = GetCurrentThreadId();
    do {
        hr = ex ? ((ResetEx_t)alt)(dev, pp, modus) : ((Reset_t)alt)(dev, pp);
    } while (umgeschrieben && FAILED(hr) && anderes_format_versuchen(hr, pp));
    innen = davor;

#ifdef SPIEL_BLOODMONEY
    if (ist_blood_money() && METHODE(dev, DEV_SetTexture) != textur) methode_tauschen(dev, DEV_SetTexture, blood_SetTexture, TRUE);
#endif
#ifdef MIT_FILTER
    if (METHODE(dev, DEV_SetzenSampler) != sampler) methode_tauschen(dev, DEV_SetzenSampler, fi_SetSamplerState, TRUE);
    if (SUCCEEDED(hr)) fi_geraet(dev);
#endif
    if (SUCCEEDED(hr)) {
        contracts_geraet(dev);
        anzeigen_geraet(dev);
    }
    if (umgeschrieben && SUCCEEDED(hr)) groesse_melden();
    if (umgeschrieben) angaben_zurueck(pp, &wunsch);
    return hr;
}

static HRESULT WINAPI neu_Reset(void *dev, PP *pp)
{
    return zuruecksetzen(dev, pp, NULL, FALSE);
}

static HRESULT WINAPI neu_ResetEx(void *dev, PP *pp, void *modus)
{
    return zuruecksetzen(dev, pp, modus, TRUE);
}

static HWND ziel_umrechnen(HWND ziel)
{
#ifdef SPIEL_SYBERIA2
    if (z.aktiv && SPIELFENSTER(ziel)) return z.bild;
#endif
    return z.aktiv && ziel == z.fenster ? z.bild : ziel;
}

static void zwischendurch(void)
{
    static DWORD zuletzt;
    DWORD jetzt = GetTickCount();
    if (!z.aktiv || jetzt - zuletzt < 100) return;
    zuletzt = jetzt;
    balken_erneuern();
    eingabe_umbiegen();
    eingabe_freigeben();
    zeiger_verstecken();
    maus_richten();
    ton_nachsehen();
    metro_bild_richten();
    metro_tasten_freigeben();
    leiste_nachsehen();
    syberia_nachsehen();
}

static int hoechstens(void)
{
    if (ist_contracts()) return GEBREMST ? 0 : 60;
    if (spiel_hoechstens_60()) return H2_UHR_DA ? 500 : 60;
    if (!GEBREMST) return 0;
    return spiel_mit_grober_uhr() ? 240 : 60;
}

static void bremsen(void)
{
    typedef HANDLE (WINAPI *Wecker_t)(void *, LPCWSTR, DWORD, DWORD);
    static LONGLONG sekunde, naechstes;
    static HANDLE wecker;
    LARGE_INTEGER t, wann;
    LONGLONG rest, takt;

    if (!z.aktiv || !hoechstens()) return;
    if (!sekunde) {
        Wecker_t anlegen = (Wecker_t)GetProcAddress(GetModuleHandleA("kernel32.dll"), "CreateWaitableTimerExW");
        if (anlegen) wecker = anlegen(NULL, NULL, 2, 0x1F0003);
        QueryPerformanceFrequency(&t);
        sekunde = t.QuadPart;
    }
    takt = sekunde / hoechstens();
    QueryPerformanceCounter(&t);
    rest = naechstes - t.QuadPart;
    if (rest > takt || rest < -takt) naechstes = t.QuadPart;
    else if (rest > sekunde / 1000) {
        wann.QuadPart = -((rest - sekunde / 2000) * 10000000 / sekunde);
        if (wecker && SetWaitableTimer(wecker, &wann, 0, NULL, NULL, FALSE)) WaitForSingleObject(wecker, 50);
        else Sleep((DWORD)(rest * 1000 / sekunde));
    }
    for (QueryPerformanceCounter(&t); t.QuadPart < naechstes; QueryPerformanceCounter(&t)) Sleep(0);
    naechstes += takt;
}

static void nur_ganzes_bild(const RECT **von, const RECT **nach, const void **teil)
{
    const RECT *r = *nach;
    if (!z.aktiv) return;
    if (!z.ausschnitte) { *von = *nach = NULL; *teil = NULL; }
    else if (r && !r->left && !r->top && r->right == z.breite && r->bottom == z.hoehe) *nach = NULL;
}

static void bild_vorbereiten(void)
{
    bremsen();
    zwischendurch();
    maus_halten();
    anzeigen_bild();
    hitman2_figur_bild();
    if (CONTROLLER) hitman2_pad_bild();
    blood_bild();
}

static HRESULT WINAPI neu_Present(void *dev, const RECT *von, const RECT *nach, HWND ziel, const void *teil)
{
    HRESULT hr;
    bild_vorbereiten();
#ifdef SPIEL_FALLOUT2
    if (f2_bild_weglassen()) return S_OK;
#endif
    nur_ganzes_bild(&von, &nach, &teil);
    einblendung(TRUE);
    hr = ((Present_t)original(dev, DEV_Present))(dev, von, nach, ziel_umrechnen(ziel), teil);
    einblendung(FALSE);
    return hr;
}

static HRESULT WINAPI neu_PresentEx(void *dev, const RECT *von, const RECT *nach, HWND ziel, const void *teil, DWORD f)
{
    HRESULT hr;
    bild_vorbereiten();
    nur_ganzes_bild(&von, &nach, &teil);
    einblendung(TRUE);
    hr = ((PresentEx_t)original(dev, DEV_PresentEx))(dev, von, nach, ziel_umrechnen(ziel), teil, f);
    einblendung(FALSE);
    return hr;
}

static void spielmodus_eintragen(D3DDISPLAYMODE *m)
{
    m->Width = z.breite;
    m->Height = z.hoehe;
}

static HRESULT WINAPI neu_GetDisplayMode(void *dev, UINT kette, D3DDISPLAYMODE *m)
{
    HRESULT hr = ((GetAdapterDisplayMode_t)original(dev, DEV_GetDisplayMode))(dev, kette, m);
    if (SUCCEEDED(hr) && z.aktiv) spielmodus_eintragen(m);
    return hr;
}

static HRESULT WINAPI neu_GetAdapterDisplayMode(void *d3d, UINT adapter, D3DDISPLAYMODE *m)
{
    HRESULT hr = ((GetAdapterDisplayMode_t)original(d3d, D3D_GetAdapterDisplayMode))(d3d, adapter, m);
    if (SUCCEEDED(hr) && z.aktiv) spielmodus_eintragen(m);
    return hr;
}

static void WINAPI neu_SetCursorPosition(void *dev, int x, int y, DWORD f)
{
    if (z.aktiv) {
        POINT p;
        if (park.fenster || !im_vordergrund()) return;
        p.x = x;
        p.y = y;
        zu_schirm(&p);
        x = p.x;
        y = p.y;
    }
    ((SetCursorPosition_t)original(dev, DEV_SetCursorPosition))(dev, x, y, f);
}

#if defined(SPIEL_METRO) || defined(SPIEL_ABSOLUTION)
#include "dxgi.h"
#endif
#ifdef SPIEL_BLOODMONEY
#include "kette9.h"
#endif

static void *echt(const char *name)
{
    static HMODULE dll;
    if (!dll) {
        WCHAR pfad[MAX_PATH + 16];
        GetSystemDirectoryW(pfad, MAX_PATH);
#ifdef ALS_DXGI
        wcscat(pfad, L"\\dxgi.dll");
#else
        wcscat(pfad, L"\\d3d9.dll");
#endif
        dll = LoadLibraryW(pfad);
    }
    return dll ? export_suchen(dll, name) : NULL;
}

#ifdef _WIN64
#define EXPORT(typ, name, angaben) __declspec(dllexport) typ WINAPI name angaben
#else
#define EXPORT(typ, name, angaben) \
    static typ WINAPI unser_##name angaben; \
    static void *ziel_##name = (void *)unser_##name; \
    __declspec(dllexport) void name(void) { __asm__("leave\n\tjmp *%0" : : "m"(ziel_##name)); } \
    static typ WINAPI unser_##name angaben
#endif

#ifdef MIT_DIRECT3D8
#include "d3dx.h"
#endif

static void im_speicher_bleiben(void)
{
    typedef BOOL (WINAPI *Festhalten_t)(DWORD, LPCSTR, HMODULE *);
    static BOOL fertig;
    Festhalten_t festhalten = (Festhalten_t)GetProcAddress(GetModuleHandleA("kernel32.dll"), "GetModuleHandleExA");
    HMODULE wir;
    if (!fertig && festhalten) fertig = festhalten(1 | 4 , (LPCSTR)eigene_dll, &wir);
}

static void spiel_anpassen(void)
{
    patch_maus_umbiegen();
    netz_umbiegen();
    suche_umbiegen();
    breitbild_richten();
    speicher_richten();
    anzeigen_vorbereiten();
    maus_richten();
    abs_beim_laden();
    fear_umbiegen();
    fear2_umbiegen();
    batman_logo_weg();
}

#ifdef SPIEL_RISEN3
static void schlaf_genau(void)
{
    typedef UINT (WINAPI *Genau_t)(UINT);
    static BOOL fertig;
    HMODULE winmm;
    Genau_t genau;

    if (fertig || !spiel_ist_in(spiele_mit_grobem_schlaf, ANZAHL(spiele_mit_grobem_schlaf))) return;
    fertig = TRUE;
    winmm = LoadLibraryA("winmm.dll");
    genau = winmm ? (Genau_t)GetProcAddress(winmm, "timeBeginPeriod") : NULL;
    if (genau) genau(1);
}
#endif

#ifndef ALS_DXGI
EXPORT(void *, Direct3DCreate9, (UINT version))
{
    void *(WINAPI *alt)(UINT) = echt("Direct3DCreate9");
    void *d3d = alt ? alt(version) : NULL;
    im_speicher_bleiben();
    spiel_anpassen();
    schlaf_genau();
    d3dx_umbiegen();
    hitman2_einbauen();
    hitman2_mithoeren();
    contracts_einbauen();
    mafia_einbauen();
    anzeigen_einbauen();
    contracts_maus_einbauen();
    if (CONTROLLER) contracts_pad_einbauen();
    if (d3d) {
        methode_tauschen(d3d, D3D_GetAdapterDisplayMode, neu_GetAdapterDisplayMode, FALSE);
        methode_tauschen(d3d, D3D_CreateDevice, neu_CreateDevice, FALSE);
        codename_einbauen(d3d);
        syberia_einbauen(d3d);
        if (!GetModuleHandleA("dxwnd_cnc.dll")) {
            eingabe_umbiegen();
#ifdef SPIEL_BLOODMONEY
            if (ist_blood_money()) {
                blood_aufloesungen(d3d);
                blood_anzeigen_einbauen();
                blood_intro_einbauen();
            }
#endif
            if (spiel_schaltet_selbst()) umbiegen();
            dxgi_umbiegen();
        }
    }
    return d3d;
}

EXPORT(HRESULT, Direct3DCreate9Ex, (UINT version, void **d3d))
{
    HRESULT (WINAPI *alt)(UINT, void **) = echt("Direct3DCreate9Ex");
    HRESULT hr = alt ? alt(version, d3d) : D3DERR_NOTAVAILABLE;
    im_speicher_bleiben();
    if (SUCCEEDED(hr) && d3d && *d3d) {
        methode_tauschen(*d3d, D3D_GetAdapterDisplayMode, neu_GetAdapterDisplayMode, FALSE);
        methode_tauschen(*d3d, D3D_CreateDevice, neu_CreateDevice, FALSE);
        methode_tauschen(*d3d, D3D_CreateDeviceEx, neu_CreateDeviceEx, FALSE);
    }
    return hr;
}

EXPORT(int, D3DPERF_BeginEvent, (DWORD farbe, LPCWSTR name)) { return 0; }
EXPORT(int, D3DPERF_EndEvent, (void)) { return 0; }
EXPORT(void, D3DPERF_SetMarker, (DWORD farbe, LPCWSTR name)) { }
EXPORT(void, D3DPERF_SetRegion, (DWORD farbe, LPCWSTR name)) { }
EXPORT(BOOL, D3DPERF_QueryRepeatFrame, (void)) { return FALSE; }
EXPORT(void, D3DPERF_SetOptions, (DWORD werte)) { }
EXPORT(DWORD, D3DPERF_GetStatus, (void)) { return 0; }
#endif

BOOL WINAPI DllMain(HINSTANCE dll, DWORD grund, LPVOID reserviert)
{
    if (grund == DLL_PROCESS_ATTACH) {
        HMODULE user32 = GetModuleHandleA("user32.dll");
        BOOL (WINAPI *kontext)(HANDLE) = (void *)GetProcAddress(user32, "SetProcessDpiAwarenessContext");
        BOOL (WINAPI *einfach)(void) = (void *)GetProcAddress(user32, "SetProcessDPIAware");

        eigene_dll = dll;
        DisableThreadLibraryCalls(dll);
        if ((!kontext || !kontext((HANDLE)(LONG_PTR)-4)) && einfach) einfach();
        spiel_anpassen();
        mafia_beim_laden();
        hitman2_einbauen();
    }
#ifdef SPIEL_FALLOUT2
    if (grund == DLL_PROCESS_DETACH) f2_aufraeumen();
#endif
#ifdef SPIEL_CODENAME
    if (grund == DLL_PROCESS_DETACH) cn_aufraeumen();
#elif defined(SPIEL_FEAR)
    if (grund == DLL_PROCESS_DETACH) fear_aufraeumen();
#else
    if (grund == DLL_PROCESS_DETACH) anzeigen_aufraeumen();
#endif
    return TRUE;
}
