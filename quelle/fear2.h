static DWORD f2_gesetzt_um, f2_ruht_um;
static int f2_reihe;
static BOOL f2_spielt;

static BOOL fear2_gesetzt(void)
{
    DWORD jetzt = GetTickCount();
    if (jetzt == f2_gesetzt_um) return FALSE;
    f2_reihe = jetzt - f2_gesetzt_um < 200 ? f2_reihe + 1 : 1;
    f2_gesetzt_um = jetzt;
    return FALSE;
}

static void f2_nachsehen(DWORD jetzt)
{
    BOOL eben = jetzt - f2_gesetzt_um < 200;
    POINT p;

    if (!f2_spielt) {
        f2_spielt = f2_reihe >= 3 && eben;
        f2_ruht_um = jetzt;
        return;
    }
    if (z.maus_gesetzt && GetCursorPos(&p) && p.x == z.maus_schirm.x && p.y == z.maus_schirm.y) f2_ruht_um = jetzt;
    if (!eben && jetzt - f2_ruht_um >= 200) f2_spielt = FALSE;
}

static BOOL fear2_maus(POINT *p)
{
    if (!f2_spielt || !z.maus_gesetzt) return FALSE;
    p->x += z.maus_spiel.x - z.maus_schirm.x;
    p->y += z.maus_spiel.y - z.maus_schirm.y;
    return TRUE;
}

static void f2_nachgeladene_umbiegen(void)
{
    typedef BOOL (WINAPI *Auflisten)(HANDLE, HMODULE *, DWORD, DWORD *);
    static Auflisten auflisten;
    static HMODULE module[512];
    static DWORD summe_vorher;
    DWORD bytes = 0, summe = 0, i;

    if (!auflisten) auflisten = (Auflisten)GetProcAddress(GetModuleHandleA("kernel32.dll"), "K32EnumProcessModules");
    if (!auflisten || !auflisten(GetCurrentProcess(), module, sizeof(module), &bytes)) return;
    if (bytes > sizeof(module)) bytes = sizeof(module);
    for (i = 0; i < bytes / sizeof(HMODULE); i++) summe = summe * 31 + (DWORD)module[i];
    if (summe == summe_vorher) return;
    summe_vorher = summe;
    umbiegen();
}

static void f2_loesen(void)
{
    RECT r, f;
    int links = GetSystemMetrics(SM_XVIRTUALSCREEN), oben = GetSystemMetrics(SM_YVIRTUALSCREEN);

    if (maus_haelt || park.fenster || !im_vordergrund() || !GetClipCursor(&r) || !GetWindowRect(z.fenster, &f)) return;
    if (r.left <= links && r.top <= oben && r.right >= links + GetSystemMetrics(SM_CXVIRTUALSCREEN) && r.bottom >= oben + GetSystemMetrics(SM_CYVIRTUALSCREEN)) return;
    if ((r.left >= f.left && r.top >= f.top && r.right <= f.right && r.bottom <= f.bottom)
        || (!r.left && !r.top && r.right == z.breite && r.bottom == z.hoehe)) ClipCursor(NULL);
}

typedef HHOOK (WINAPI *F2Haken_t)(int, HOOKPROC, HINSTANCE, DWORD);
static HHOOK WINAPI f2_SetWindowsHookExA(int, HOOKPROC, HINSTANCE, DWORD);
static HOOKPROC f2_haken_spiel;

static Ersatz f2_frueh[] = {
    { "user32.dll", "SetWindowsHookExA", f2_SetWindowsHookExA },
};

static LRESULT CALLBACK f2_haken(int code, WPARAM w, LPARAM l)
{
    const DWORD *taste = (const DWORD *)l;
    LRESULT antwort = f2_haken_spiel(code, w, l);

    if (code || !antwort) return antwort;
    if (taste[0] == VK_LWIN || taste[0] == VK_RWIN || taste[2] & 0x20 ) return CallNextHookEx(NULL, code, w, l);
    return antwort;
}

static HHOOK WINAPI f2_SetWindowsHookExA(int art, HOOKPROC proc, HINSTANCE dll, DWORD thread)
{
    if (art == 13 && proc && (!f2_haken_spiel || f2_haken_spiel == proc)) {
        f2_haken_spiel = proc;
        proc = f2_haken;
    }
    return ((F2Haken_t)f2_frueh[0].alt)(art, proc, dll, thread);
}

static void fear2_umbiegen(void)
{
    if (!ist_fear2()) return;
    originale_suchen(f2_frueh, ANZAHL(f2_frueh));
    importe_tauschen(GetModuleHandleA(NULL), f2_frueh, ANZAHL(f2_frueh));
}

static void maus_halten_fear2(void)
{
    static DWORD module_um, loesen_um;
    DWORD jetzt = GetTickCount();

    if (!z.aktiv || !ist_fear2()) return;
    if (jetzt - module_um >= 500) {
        module_um = jetzt;
        f2_nachgeladene_umbiegen();
    }
    f2_nachsehen(jetzt);
    im_bild_halten(f2_spielt);
    if (!f2_spielt && jetzt - loesen_um >= 100) {
        loesen_um = jetzt;
        f2_loesen();
    }
}
