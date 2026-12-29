static DWORD fe_gesetzt_um;
static int fe_reihe;

static BOOL fear_gesetzt(void)
{
    DWORD jetzt = GetTickCount();
    if (jetzt == fe_gesetzt_um) return FALSE;
    fe_reihe = jetzt - fe_gesetzt_um < 200 ? fe_reihe + 1 : 1;
    fe_gesetzt_um = jetzt;
    return FALSE;
}

static BOOL WINAPI fe_SetCursorPos(int x, int y);

static Ersatz fe_ersatz[] = {
    { "user32.dll", "ClipCursor", neu_ClipCursor },
    { "user32.dll", "SetCursorPos", fe_SetCursorPos },
};

static BOOL WINAPI fe_SetCursorPos(int x, int y)
{
    fear_gesetzt();
    return SetCursorPos(x, y);
}

static void fe_nachgeladene_umbiegen(void)
{
    typedef BOOL (WINAPI *Auflisten)(HANDLE, HMODULE *, DWORD, DWORD *);
    static Auflisten auflisten;
    static HMODULE module[512];
    static DWORD summe_vorher;
    WCHAR pfad[MAX_PATH];
    DWORD bytes = 0, summe = 0, i, n, lang;

    if (!auflisten) auflisten = (Auflisten)GetProcAddress(GetModuleHandleA("kernel32.dll"), "K32EnumProcessModules");
    if (!auflisten || !auflisten(GetCurrentProcess(), module, sizeof(module), &bytes)) return;
    if (bytes > sizeof(module)) bytes = sizeof(module);
    n = bytes / sizeof(HMODULE);
    for (i = 0; i < n; i++) summe = summe * 31 + (DWORD)module[i];
    if (summe == summe_vorher) return;
    summe_vorher = summe;
    originale_suchen(fe_ersatz, ANZAHL(fe_ersatz));
    for (i = 0; i < n; i++) {
        lang = GetModuleFileNameW(module[i], pfad, MAX_PATH);
        if (lang > 4 && lang < MAX_PATH && !_wcsicmp(pfad + lang - 4, L".tmp")) importe_tauschen(module[i], fe_ersatz, ANZAHL(fe_ersatz));
    }
}

static void fe_loesen(void)
{
    RECT r, f;
    int links = GetSystemMetrics(SM_XVIRTUALSCREEN), oben = GetSystemMetrics(SM_YVIRTUALSCREEN);

    if (maus_haelt || park.fenster || !im_vordergrund() || !GetClipCursor(&r) || !GetWindowRect(z.fenster, &f)) return;
    if (r.left <= links && r.top <= oben && r.right >= links + GetSystemMetrics(SM_CXVIRTUALSCREEN) && r.bottom >= oben + GetSystemMetrics(SM_CYVIRTUALSCREEN)) return;
    if ((r.left >= f.left && r.top >= f.top && r.right <= f.right && r.bottom <= f.bottom)
        || (!r.left && !r.top && r.right == z.breite && r.bottom == z.hoehe)) ClipCursor(NULL);
}

static BOOL fe_ohne_filme(void)
{
    static char text[65536];
    char pfad[MAX_PATH], *p, *ende;
    DWORD n = GetModuleFileNameA(NULL, pfad, MAX_PATH), gelesen = 0;
    HANDLE datei;

    if (!n || n >= MAX_PATH || !(p = strrchr(pfad, '\\')) || p + 14 > pfad + MAX_PATH) return FALSE;
    strcpy(p + 1, "autoexec.cfg");
    datei = CreateFileA(pfad, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    if (datei == INVALID_HANDLE_VALUE) return FALSE;
    if (!ReadFile(datei, text, sizeof(text) - 1, &gelesen, NULL)) gelesen = 0;
    CloseHandle(datei);
    text[gelesen] = 0;
    for (p = text; p; p = ende ? ende + 1 : NULL) {
        ende = strchr(p, '\n');
        while (*p == ' ' || *p == '\t') p++;
        if (_strnicmp(p, "\"DisableMovies\"", 15)) continue;
        p += 15;
        while (*p == ' ' || *p == '\t') p++;
        return !strncmp(p, "\"1\"", 3);
    }
    return FALSE;
}

static void fe_startbild(void)
{
    static const int tasten[] = { VK_LBUTTON, VK_RBUTTON, VK_RETURN, VK_SPACE, VK_ESCAPE };
    static DWORD seit, zuletzt;
    static BOOL fertig;
    DWORD jetzt = GetTickCount();
    int i;

    if (fertig) return;
    if (!seit) {
        if (!fe_ohne_filme()) {
            fertig = TRUE;
            return;
        }
        seit = jetzt ? jetzt : 1;
    }
    if (jetzt - seit > 20000) fertig = TRUE;
    if (jetzt - seit > 4500 && im_vordergrund())
        for (i = 0; i < ANZAHL(tasten); i++) if (GetAsyncKeyState(tasten[i]) & 0x8000) fertig = TRUE;
    if (fertig || jetzt - zuletzt < 250) return;
    zuletzt = jetzt;
    PostMessageA(z.fenster, WM_KEYDOWN, VK_F24, 1);
    PostMessageA(z.fenster, WM_KEYUP, VK_F24, 0xC0000001);
}

#define DI_EnumDevices 4

typedef BOOL (WINAPI *FeRuf_t)(const DWORD *geraet, void *wert);
typedef HRESULT (WINAPI *FeAuflisten_t)(void *di, DWORD art, FeRuf_t ruf, void *wert, DWORD f);
typedef HRESULT (WINAPI *FeAnlegen_t)(HINSTANCE, DWORD, const GUID *, void **, void *);
typedef HHOOK (WINAPI *FeHaken_t)(int, HOOKPROC, HINSTANCE, DWORD);
typedef struct { FeRuf_t ruf; void *wert; } FeFrage;

static HRESULT WINAPI fe_DirectInput8Create(HINSTANCE, DWORD, const GUID *, void **, void *);
static HHOOK WINAPI fe_SetWindowsHookExA(int, HOOKPROC, HINSTANCE, DWORD);
static HHOOK WINAPI fe_SetWindowsHookExW(int, HOOKPROC, HINSTANCE, DWORD);

static Ersatz fe_frueh[] = {
    { "dinput8.dll", "DirectInput8Create", fe_DirectInput8Create },
    { "user32.dll", "SetWindowsHookExA", fe_SetWindowsHookExA },
    { "user32.dll", "SetWindowsHookExW", fe_SetWindowsHookExW },
};

static BOOL WINAPI fe_geraet(const DWORD *geraet, void *wert)
{
    FeFrage *frage = wert;
    BYTE art = (BYTE)geraet[9];
    return art < 0x12 || art > 0x18 ? TRUE : frage->ruf(geraet, frage->wert);
}

static HRESULT WINAPI fe_EnumDevices(void *di, DWORD art, FeRuf_t ruf, void *wert, DWORD f)
{
    FeAuflisten_t alt = (FeAuflisten_t)original(di, DI_EnumDevices);
    FeFrage frage;
    if (!ruf) return alt(di, art, ruf, wert, f);
    frage.ruf = ruf;
    frage.wert = wert;
    return alt(di, art, fe_geraet, &frage, f);
}

static void fear_geraete(void *di)
{
    if (ist_fear()) methode_tauschen(di, DI_EnumDevices, fe_EnumDevices, FALSE);
}

static HRESULT WINAPI fe_DirectInput8Create(HINSTANCE inst, DWORD fassung, const GUID *art, void **di, void *aussen)
{
    HRESULT hr = ((FeAnlegen_t)fe_frueh[0].alt)(inst, fassung, art, di, aussen);
    if (SUCCEEDED(hr) && di && *di) fear_geraete(*di);
    return hr;
}

static HHOOK WINAPI fe_SetWindowsHookExA(int art, HOOKPROC proc, HINSTANCE dll, DWORD thread)
{
    return art == 13 ? NULL : ((FeHaken_t)fe_frueh[1].alt)(art, proc, dll, thread);
}

static HHOOK WINAPI fe_SetWindowsHookExW(int art, HOOKPROC proc, HINSTANCE dll, DWORD thread)
{
    return art == 13 ? NULL : ((FeHaken_t)fe_frueh[2].alt)(art, proc, dll, thread);
}

static void fear_umbiegen(void)
{
    if (!ist_fear()) return;
    fear_anzeigen();
    fear_dateien();
    originale_suchen(fe_frueh, ANZAHL(fe_frueh));
    importe_tauschen(GetModuleHandleA(NULL), fe_frueh + !fe_frueh[0].alt, ANZAHL(fe_frueh) - !fe_frueh[0].alt);
}

static void maus_halten_fear(void)
{
    static DWORD module_um, loesen_um;
    DWORD jetzt = GetTickCount();
    BOOL spielt = fe_reihe >= 3 && jetzt - fe_gesetzt_um < 200;

    if (!z.aktiv || !ist_fear()) return;
    fe_startbild();
    if (jetzt - module_um >= 500) {
        module_um = jetzt;
        fe_nachgeladene_umbiegen();
    }
    im_bild_halten(spielt);
    if (!spielt && jetzt - loesen_um >= 100) {
        loesen_um = jetzt;
        fe_loesen();
    }
}
