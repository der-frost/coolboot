#define UNSICHTBAR (WS_EX_LAYERED | WS_EX_TRANSPARENT)

#ifdef _WIN64
#define ZEIGER_SETZEN "SetWindowLongPtr"
#else
#define ZEIGER_SETZEN "SetWindowLong"
#endif

static struct {
    HWND fenster;
    BOOL schaltet;
    LONG vorher;
    POINT maus;
    HWND eingehaengt;
    WNDPROC alt_proc;
} park;

static BOOL parken_erlaubt(HWND h);

static void *user32_direkt(const char *name)
{
    return echte_adresse("user32.dll", name);
}

static HWND wirklich_vorn(void)
{
    HWND (WINAPI *fragen)(void) = user32_direkt("GetForegroundWindow");
    return fragen();
}

static BOOL im_vordergrund(void)
{
    DWORD prozess = 0;
    GetWindowThreadProcessId(wirklich_vorn(), &prozess);
    return prozess == GetCurrentProcessId();
}

static LONG fensterwert(HWND h, int welcher)
{
    LONG (WINAPI *lesen)(HWND, int) = user32_direkt("GetWindowLongA");
    return lesen(h, welcher);
}

static BOOL park_maus(POINT *p)
{
    if (!park.fenster) return FALSE;
    *p = park.maus;
    return TRUE;
}

static void unsichtbar(HWND h, BOOL an)
{
    LONG (WINAPI *setzen)(HWND, int, LONG) = user32_direkt(IsWindowUnicode(h) ? "SetWindowLongW" : "SetWindowLongA");
    BOOL (WINAPI *deckkraft)(HWND, COLORREF, BYTE, DWORD) = user32_direkt("SetLayeredWindowAttributes");
    BOOL (WINAPI *lage)(HWND, HWND, int, int, int, int, UINT) = user32_direkt("SetWindowPos");
    LONG stil = fensterwert(h, GWL_EXSTYLE);

    park.schaltet = TRUE;
    if (an) {
        park.vorher = stil & UNSICHTBAR;
        setzen(h, GWL_EXSTYLE, stil | UNSICHTBAR);
        deckkraft(h, 0, 0, LWA_ALPHA);
        lage(h, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
    else {
        deckkraft(h, 0, 255, LWA_ALPHA);
        setzen(h, GWL_EXSTYLE, (stil & ~UNSICHTBAR) | park.vorher);
        lage(h, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
    park.schaltet = FALSE;
}

static void entparken(void)
{
    HWND h = park.fenster;
    if (!h) return;
    park.fenster = NULL;
    unsichtbar(h, FALSE);
}

static UINT park_meldung(void)
{
    static UINT nummer;
    if (!nummer) nummer = RegisterWindowMessageA("dxwnd_alternative_entparken");
    return nummer;
}

static LRESULT CALLBACK parken_proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    BOOL unicode = IsWindowUnicode(h);

    if (park.schaltet && h == park.eingehaengt && (m == WM_WINDOWPOSCHANGING || m == WM_STYLECHANGING)) return 0;

    if (h == park.fenster) {
        switch (m) {
        case WM_WINDOWPOSCHANGING:
            ((WINDOWPOS *)l)->flags |= SWP_NOZORDER | SWP_NOACTIVATE;
            break;
        case WM_STYLECHANGING:
            if ((int)w == GWL_EXSTYLE) ((STYLESTRUCT *)l)->styleNew |= UNSICHTBAR;
            break;
        case WM_ACTIVATE:
            if (LOWORD(w) == WA_INACTIVE) return 0;
            PostMessageA(h, park_meldung(), 0, 0);
            break;
        case WM_ACTIVATEAPP:
            if (!w) return 0;
            break;
        case WM_KILLFOCUS:
            return 0;
        case WM_NCACTIVATE:
            if (!w) return unicode ? DefWindowProcW(h, m, w, l) : DefWindowProcA(h, m, w, l);
            break;
        case WM_SYSCOMMAND:
            if ((w & 0xFFF0) == SC_RESTORE) {
                entparken();
                return 0;
            }
        }
        if (m == park_meldung()) {
            if (wirklich_vorn() == h) entparken();
            return 0;
        }
    }
    if (m == WM_NCDESTROY && h == park.eingehaengt) {
        WNDPROC alt = park.alt_proc;
        memset(&park, 0, sizeof(park));
        return unicode ? CallWindowProcW(alt, h, m, w, l) : CallWindowProcA(alt, h, m, w, l);
    }
    return unicode ? CallWindowProcW(park.alt_proc, h, m, w, l) : CallWindowProcA(park.alt_proc, h, m, w, l);
}

static void naechstes_nach_vorn(HWND h)
{
    typedef HRESULT (WINAPI *Merkmal)(HWND, DWORD, void *, DWORD);
    HMODULE dwm = LoadLibraryA("dwmapi.dll");
    Merkmal merkmal = dwm ? (Merkmal)GetProcAddress(dwm, "DwmGetWindowAttribute") : NULL;
    BOOL (WINAPI *holen)(HWND) = user32_direkt("SetForegroundWindow");
    HWND w;

    if (wirklich_vorn() != h) return;
    for (w = GetTopWindow(NULL); w; w = GetWindow(w, GW_HWNDNEXT)) {
        DWORD verborgen = 0;
        if (w == h || !IsWindowVisible(w) || IsIconic(w) || GetWindow(w, GW_OWNER)) continue;
        if (fensterwert(w, GWL_EXSTYLE) & (WS_EX_TOOLWINDOW | 0x08000000 )) continue;
        if (merkmal && !merkmal(w, 14 , &verborgen, sizeof(verborgen)) && verborgen) continue;
        holen(w);
        return;
    }
    holen(GetShellWindow());
}

static void parken(HWND h)
{
    BOOL (WINAPI *lage)(HWND, WINDOWINFO *) = user32_direkt("GetWindowInfo");
    BOOL unicode = IsWindowUnicode(h);
    WINDOWINFO info;
    int b, hoch;

    info.cbSize = sizeof(info);
    if (!lage(h, &info)) return;
    if (park.eingehaengt != h) {
        LONG_PTR (WINAPI *setzen)(HWND, int, LONG_PTR) = user32_direkt(unicode ? ZEIGER_SETZEN "W" : ZEIGER_SETZEN "A");
        park.eingehaengt = h;
        park.alt_proc = (WNDPROC)setzen(h, GWLP_WNDPROC, (LONG_PTR)parken_proc);
    }
    b = info.rcClient.right - info.rcClient.left;
    hoch = info.rcClient.bottom - info.rcClient.top;
    park.maus.x = info.rcClient.left + b / 2;
    park.maus.y = info.rcClient.top + hoch / 2;
    park.fenster = h;
    unsichtbar(h, TRUE);
    naechstes_nach_vorn(h);
    PostMessageA(h, WM_MOUSEMOVE, 0, MAKELPARAM(b / 2, hoch / 2));
}

static LRESULT CALLBACK minimieren_abfangen(int art, WPARAM w, LPARAM l)
{
    if (art == HCBT_MINMAX) {
        int wie = LOWORD(l);
        HWND h = (HWND)w;
        if ((wie == SW_SHOWMINIMIZED || wie == SW_MINIMIZE || wie == SW_SHOWMINNOACTIVE || wie == 11 )
            && parken_erlaubt(h)) {
            if (park.fenster != h) parken(h);
            else if (wirklich_vorn() == h) entparken();
            return 1;
        }
    }
    return CallNextHookEx(NULL, art, w, l);
}

static void parken_vorbereiten(DWORD thread)
{
    static DWORD fertig[16];
    int i;
    for (i = 0; i < ANZAHL(fertig) && fertig[i]; i++)
        if (fertig[i] == thread) return;
    if (i < ANZAHL(fertig) && SetWindowsHookExA(WH_CBT, minimieren_abfangen, NULL, thread)) fertig[i] = thread;
}

static HWND WINAPI neu_GetForegroundWindow(void)
{
#ifdef SPIEL_ABSOLUTION
    if (z.aktiv) return z.fenster;
#endif
#ifdef MIT_SYBERIA
    if (z.aktiv) return z.fenster;
#endif
    return park.fenster ? park.fenster : GetForegroundWindow();
}

static HWND WINAPI neu_GetActiveWindow(void)
{
#ifdef MIT_SYBERIA
    if (z.aktiv && !GetActiveWindow()) return z.fenster;
#endif
    return park.fenster ? park.fenster : GetActiveWindow();
}

static HWND WINAPI neu_GetFocus(void)
{
    return park.fenster ? park.fenster : GetFocus();
}

static SHORT WINAPI neu_GetAsyncKeyState(int taste)
{
    return park.fenster ? 0 : GetAsyncKeyState(taste);
}

#define PARKEN_ERSATZ \
    { "user32.dll", "GetForegroundWindow", neu_GetForegroundWindow }, \
    { "user32.dll", "GetActiveWindow", neu_GetActiveWindow }, \
    { "user32.dll", "GetFocus", neu_GetFocus }, \
    { "user32.dll", "GetAsyncKeyState", neu_GetAsyncKeyState }
