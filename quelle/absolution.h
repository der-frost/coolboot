#define ABS_BREITE     (*(volatile int *)0x105B0F8)
#define ABS_HOEHE      (*(volatile int *)0x105B114)
#define ABS_VOLLBILD   (*(volatile int *)0x105B14C)
#define ABS_EXKLUSIV   (*(volatile int *)0x105B168)
#define ABS_VERHAELTNIS (*(volatile int *)0x105B1D8)
#define ABS_MINIMIERT  (*(volatile int *)0x105B2D4)
#define ABS_STARTMENUE (*(volatile int *)0x1161B48)
#define ABS_EINSTELLEN 0x8B9957

static BOOL abs_passt(void)
{
    static int passt = -1;
    BYTE *exe = (BYTE *)GetModuleHandleA(NULL);

    if (passt < 0)
        passt = spiel_schaltet_selbst() && exe == (BYTE *)0x400000
             && ((IMAGE_NT_HEADERS *)(exe + ((IMAGE_DOS_HEADER *)exe)->e_lfanew))->OptionalHeader.SizeOfImage > 0x1161C00 - 0x400000
             && !memcmp((void *)ABS_EINSTELLEN, "\x39\x1D\x50\xB1\x05\x01\x0F\x95\x45\xEB\x39\x1D\x6C\xB1\x05\x01\x0F\x95\x45\xEA", 20);
    return passt;
}

static const struct { DWORD ort; int laenge; const char *alt; int stelle; char neu; } abs_startfilme[] = {
    { 0xE7C627, 32, "EnableSplashScreen=1\nBOOT_MOVIE=", 19, '0' },
    { 0xE7C63C, 11, "BOOT_MOVIE=", 0, 'X' },
};

static void abs_intro_weg(void)
{
    static BOOL fertig;
    int i;

    if (fertig || !INTRO_WEG || !abs_passt()) return;
    fertig = TRUE;
    for (i = 0; i < ANZAHL(abs_startfilme); i++)
        if (memcmp((void *)abs_startfilme[i].ort, abs_startfilme[i].alt, abs_startfilme[i].laenge)) return;
    for (i = 0; i < ANZAHL(abs_startfilme); i++) exe_schreiben((BYTE *)abs_startfilme[i].ort + abs_startfilme[i].stelle, &abs_startfilme[i].neu, 1);
}

#define ABS_IMPORT_SEITE ((void **)0xE2C81C)
#define ABS_IMPORT_ANLEGEN ((void **)0xE2CB20)
#define ABS_IMPORT_RECHTE ((void **)0xE2CB18)

typedef void *(WINAPI *AbsSeite_t)(void *, const char *, const char *, DWORD, DWORD, DWORD_PTR);
static AbsSeite_t abs_seite;

static void *WINAPI neu_InternetOpenUrlA(void *netz, const char *adresse, const char *kopf, DWORD laenge, DWORD f, DWORD_PTR dazu)
{
    static const char server[] = "https://hm5.os.eidos.com";
    if (adresse && !strncmp(adresse, server, sizeof(server) - 1)) return NULL;
    return abs_seite(netz, adresse, kopf, laenge, f, dazu);
}

static void abs_nicht_warten(void)
{
    if (abs_seite || !abs_passt() || !*ABS_IMPORT_SEITE) return;
    abs_seite = (AbsSeite_t)*ABS_IMPORT_SEITE;
    zeiger_tauschen(ABS_IMPORT_SEITE, neu_InternetOpenUrlA);
    if (!*ABS_IMPORT_ANLEGEN || !*ABS_IMPORT_RECHTE) return;
    suche_ersatz[0].alt = *ABS_IMPORT_ANLEGEN;
    suche_ersatz[1].alt = *ABS_IMPORT_RECHTE;
    zeiger_tauschen(ABS_IMPORT_ANLEGEN, neu_CoCreateInstance);
    zeiger_tauschen(ABS_IMPORT_RECHTE, neu_CoSetProxyBlanket);
}

static void abs_beim_laden(void)
{
    abs_nicht_warten();
    abs_intro_weg();
}

static int WINAPI neu_BinkWait(void *film)
{
    typedef int (WINAPI *Warten_t)(void *);
    static Warten_t echt_warten;
    DWORD *f = (DWORD *)film;

    if (f && INTRO_WEG && abs_passt() && f[3] < f[2]
        && ((f[0] == 1280 && f[1] == 720 && f[2] == 1923 && ABS_STARTMENUE == 0xB) || (f[0] == 1920 && f[1] == 1080 && f[2] == 650)))
        f[2] = f[3] + 1;
    if (!echt_warten) echt_warten = (Warten_t)echte_adresse("binkw32.dll", "_BinkWait@4");
    return echt_warten ? echt_warten(film) : 0;
}

static void abs_form(int *b, int *h)
{
    MONITORINFO info;

    if (!abs_passt() || !ABS_EXKLUSIV || ABS_VERHAELTNIS) return;
    info.cbSize = sizeof(info);
    if (!GetMonitorInfoA(MonitorFromWindow(z.fenster, MONITOR_DEFAULTTONEAREST), &info)) return;
    *h = MulDiv(*b, info.rcMonitor.bottom - info.rcMonitor.top, info.rcMonitor.right - info.rcMonitor.left);
}

static void abs_fenstergroesse(int *b, int *h)
{
    int breite;

    if (!abs_passt() || !ABS_VOLLBILD || ABS_EXKLUSIV) return;
    breite = ABS_BREITE;
    if (breite < 320 || breite > 16384) return;
    *h = MulDiv(*h, breite, *b);
    *b = breite;
}

static volatile BOOL abs_leer;

static struct { BOOL voll, ok; int breite, hoehe; } abs_wunsch;
static UINT abs_nummer;

static BOOL abs_stil_voll(LONG stil)
{
    return (stil & WS_POPUP) && (stil & WS_CAPTION) != WS_CAPTION;
}

static void abs_fuellen(void)
{
    RECT r;
    if (!z.bild || !IsWindow(z.bild)) z.bild = bild_anlegen();
    if (z.bild && GetClientRect(z.fenster, &r) && r.right > 0 && r.bottom > 0)
        SetWindowPos(z.bild, HWND_TOP, 0, 0, r.right, r.bottom, SWP_NOACTIVATE);
}

static void abs_schwaerzen(void)
{
    RECT r;
    HDC dc;

    if (!abs_leer) return;
    RedrawWindow(z.fenster, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);
    if (z.bild && GetClientRect(z.bild, &r) && (dc = GetDC(z.bild)) != NULL) {
        FillRect(dc, &r, (HBRUSH)GetStockObject(BLACK_BRUSH));
        ReleaseDC(z.bild, dc);
    }
    abs_leer = FALSE;
}

static void abs_ausfuehren(void)
{
    static int zuletzt_b, zuletzt_h;
    HMONITOR monitor = MonitorFromWindow(z.fenster, MONITOR_DEFAULTTONEAREST);
    MONITORINFO info;
    int b = abs_wunsch.breite, h = abs_wunsch.hoehe;
    BOOL vorher = z.aktiv;
    RECT r;

    if (!abs_wunsch.voll) {
        if (!z.aktiv) abs_fuellen();
        abs_wunsch.ok = z.bild != NULL;
        return;
    }
    abs_wunsch.ok = vollbild_an(z.fenster, monitor, b, h);
    if (!abs_wunsch.ok) return;

    bildform(&b, &h);
    abs_fenstergroesse(&b, &h);
    info.cbSize = sizeof(info);
    if (MIT_RAHMEN && vorher && (b != zuletzt_b || h != zuletzt_h) && !IsZoomed(z.fenster) && GetClientRect(z.fenster, &r)
        && r.right == z.gelegt_b && r.bottom == z.gelegt_h && GetMonitorInfoA(monitor, &info)) {
        z.eigene_aenderung = TRUE;
        mit_rahmen_hinlegen(&info.rcWork);
        z.eigene_aenderung = FALSE;
        innenflaeche_lesen();
    }
    zuletzt_b = b;
    zuletzt_h = h;
}

static void abs_verlassen(void)
{
    entparken();
    zeiger_zeigen(FALSE);
    z.aktiv = FALSE;
    maus_halten();
    eingabe_anpassen();
}

static BOOL abs_meldung(HWND fenster, UINT meldung, WPARAM w, LPARAM l)
{
    RECT r;

    if (fenster != z.fenster) return FALSE;
    if (abs_nummer && meldung == abs_nummer) {
        abs_ausfuehren();
        abs_schwaerzen();
        return TRUE;
    }
    if (meldung == WM_ERASEBKGND && abs_leer && GetClientRect(fenster, &r)) {
        FillRect((HDC)w, &r, (HBRUSH)GetStockObject(BLACK_BRUSH));
        return TRUE;
    }
    if (z.aktiv && !z.eigene_aenderung && meldung == WM_STYLECHANGING && (int)w == GWL_STYLE
        && !abs_stil_voll(((STYLESTRUCT *)l)->styleNew) && !(abs_passt() && ABS_VOLLBILD)) abs_verlassen();
    if (z.aktiv && meldung == WM_ACTIVATE) {
        if (LOWORD(w) == WA_INACTIVE) {
            maus_halten();
            return TRUE;
        }
        if (abs_passt() && ABS_MINIMIERT) {
            if (z.unicode) CallWindowProcW(z.alt_proc, fenster, WM_SIZE, SIZE_RESTORED, MAKELPARAM(z.breite, z.hoehe));
            else CallWindowProcA(z.alt_proc, fenster, WM_SIZE, SIZE_RESTORED, MAKELPARAM(z.breite, z.hoehe));
        }
    }
    if (z.aktiv && !z.eigene_aenderung && meldung == WM_STYLECHANGING && (int)w == GWL_STYLE)
        ((STYLESTRUCT *)l)->styleNew |= ((STYLESTRUCT *)l)->styleOld & WS_VISIBLE;
    if (meldung == WM_CLOSE) entparken();
    if (!z.aktiv && meldung == WM_SIZE && z.bild && GetClientRect(fenster, &r) && r.right > 0 && r.bottom > 0)
        SetWindowPos(z.bild, HWND_TOP, 0, 0, r.right, r.bottom, SWP_NOACTIVATE);
    return FALSE;
}

static BOOL abs_auftrag(HWND fenster, BOOL voll, int breite, int hoehe)
{
    DWORD_PTR antwort;

    if (!IsWindow(fenster)) return FALSE;
    if (!abs_nummer) abs_nummer = RegisterWindowMessageA("DXWND_ALTERNATIVE_AUFTRAG");
    if (z.fenster != fenster) {
        memset(&z, 0, sizeof(z));
        z.unicode = IsWindowUnicode(fenster);
        z.alt_proc = (WNDPROC)(z.unicode ? GetWindowLongPtrW(fenster, GWLP_WNDPROC) : GetWindowLongPtrA(fenster, GWLP_WNDPROC));
        z.fenster = fenster;
        proc_setzen(fenster_proc);
    }
    abs_wunsch.voll = voll;
    abs_wunsch.breite = breite;
    abs_wunsch.hoehe = hoehe;
    abs_wunsch.ok = FALSE;
    if (GetWindowThreadProcessId(fenster, NULL) == GetCurrentThreadId()) {
        abs_ausfuehren();
        abs_schwaerzen();
    }
    else SendMessageTimeoutA(fenster, abs_nummer, 0, 0, SMTO_NORMAL, 5000, &antwort);
    return abs_wunsch.ok;
}

static volatile LONG abs_spielt, abs_mit_maus;
static POINT abs_gelesen;
static BOOL abs_hat_gelesen;

static int WINAPI neu_ShowCursor(BOOL zeigen)
{
    abs_spielt = !zeigen;
    return ShowCursor(zeigen);
}

static BOOL abs_maus_lesen(POINT *p)
{
    if (!z.aktiv || !(park_maus(p) || GetCursorPos(p))) return FALSE;
    zu_spiel(p);
    abs_gelesen = *p;
    abs_hat_gelesen = TRUE;
    return TRUE;
}

static BOOL abs_maus_setzen(int x, int y)
{
    return z.aktiv && abs_hat_gelesen && x == abs_gelesen.x && y == abs_gelesen.y;
}

static void WINAPI neu_mouse_event(DWORD f, DWORD x, DWORD y, DWORD daten, ULONG_PTR dazu)
{
    if (z.aktiv && (park.fenster || !im_vordergrund())) return;
    mouse_event(f, x, y, daten, dazu);
}

static BOOL abs_draussen(void)
{
    RECT r = z.sicht;
    POINT p;
    OffsetRect(&r, z.schirm.left, z.schirm.top);
    return !maus_haelt && GetCursorPos(&p) && !PtInRect(&r, p);
}

static HRESULT WINAPI abs_GetDeviceState(void *dev, DWORD groesse, void *daten)
{
    typedef HRESULT (WINAPI *DiStand_t)(void *, DWORD, void *);
    static BYTE vorher[8];
    HRESULT hr = ((DiStand_t)original(dev, DI_GetDeviceState))(dev, groesse, daten);
    BYTE *knoepfe = (BYTE *)daten + 12;
    LONG *achsen = (LONG *)daten;
    DWORD i;

    if (!z.aktiv || FAILED(hr) || !daten) return hr;
    if (park.fenster || !im_vordergrund()) {
        memset(daten, 0, groesse);
        return hr;
    }
    if (groesse != 16 && groesse != 20) return hr;
    if (abs_draussen()) {
        memset(daten, 0, 12);
        for (i = 0; i < groesse - 12; i++) knoepfe[i] &= vorher[i];
    }
    else if (achsen[0] || achsen[1]) abs_mit_maus = TRUE;
    memcpy(vorher, knoepfe, groesse - 12);
    return hr;
}

static DWORD WINAPI neu_XInputGetState(DWORD nummer, void *stand)
{
    typedef DWORD (WINAPI *Stand_t)(DWORD, void *);
    static Stand_t echt_fragen;
    DWORD ergebnis;
    BYTE *b = (BYTE *)stand;
    SHORT *stick = (SHORT *)(b + 8);
    int i;

    if (!echt_fragen) echt_fragen = (Stand_t)echte_adresse("xinput9_1_0.dll", "XInputGetState");
    if (!echt_fragen) return 1167;
    ergebnis = echt_fragen(nummer, stand);
    if (ergebnis || !stand) return ergebnis;
    if (*(WORD *)(b + 4) || b[6] > 60 || b[7] > 60) abs_mit_maus = FALSE;
    for (i = 0; i < 4; i++) if (stick[i] > 12000 || stick[i] < -12000) abs_mit_maus = FALSE;
    return ergebnis;
}

static void maus_halten_absolution(void)
{
    im_bild_halten(abs_spielt && abs_mit_maus);
}
