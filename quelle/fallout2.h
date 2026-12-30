static BOOL f2_meldungen;

static BOOL aufloesungspatch(void)
{
    return f2_meldungen;
}

static int f2_sfall(const char *was)
{
    char pfad[MAX_PATH + 16], *ende;

    if (!GetModuleHandleA("f2_res.dll")) return 0;
    if (!GetModuleFileNameA(NULL, pfad, MAX_PATH)) return 0;
    ende = strrchr(pfad, '\\');
    if (!ende) return 0;
    strcpy(ende + 1, "ddraw.ini");
    return (int)GetPrivateProfileIntA("Graphics", was, 0, pfad);
}

static int f2_datei(const char *teil, const char *name, const void *datei, BOOL weit)
{
    WCHAR t[40], n[40];
    if (!weit) return (int)GetPrivateProfileIntA(teil, name, 0, (LPCSTR)datei);
    if (lstrlenA(teil) > 39 || lstrlenA(name) > 39) return 0;
    wsprintfW(t, L"%hs", teil);
    wsprintfW(n, L"%hs", name);
    return (int)GetPrivateProfileIntW(t, n, 0, (LPCWSTR)datei);
}

#define F2_ZEILEN 600

static int f2_breite(void)
{
    int b = GetSystemMetrics(SM_CXSCREEN), h = GetSystemMetrics(SM_CYSCREEN);
    if (b <= 0 || h <= 0) return 800;
    b = MulDiv(F2_ZEILEN, b, h) & ~1;
    return b < 640 ? 640 : b;
}

static int f2_antwort(const char *teil, const char *name, const void *datei, BOOL weit)
{
    int art, b, h;

    if (!teil || !name) return -1;
    if (!lstrcmpiA(teil, "Graphics")) {
        if (lstrcmpiA(name, "Mode")) return -1;
        art = f2_sfall("Mode");
        return art == 5 || art == 6 ? 4 : -1;
    }
    if (!lstrcmpiA(teil, "INPUT")) {
        if (!lstrcmpiA(name, "EXTRA_WIN_MSG_CHECKS")) return 1;
        if (lstrcmpiA(name, "ALT_MOUSE_INPUT") || !GetModuleHandleA("f2_res.dll")) return -1;
        if (f2_sfall("Mode") >= 4) {
            b = f2_sfall("GraphicsWidth");
            h = f2_sfall("GraphicsHeight");
            if (b && h && (b != f2_datei("MAIN", "SCR_WIDTH", datei, weit) || h != f2_datei("MAIN", "SCR_HEIGHT", datei, weit))) {
                f2_meldungen = f2_datei(teil, name, datei, weit) != 0;
                return -1;
            }
        }
        f2_meldungen = TRUE;
        return 1;
    }
    if (lstrcmpiA(teil, "MAIN") || f2_sfall("Mode") >= 4) return -1;
    if (GROESSER) {
        if (!lstrcmpiA(name, "SCR_WIDTH")) return f2_breite();
        if (!lstrcmpiA(name, "SCR_HEIGHT")) return F2_ZEILEN;
        if (!lstrcmpiA(name, "SCALE_2X")) return 0;
    }
    if (!lstrcmpiA(name, "GRAPHICS_MODE")) return 2;
    if (!lstrcmpiA(name, "WINDOWED") || !lstrcmpiA(name, "WINDOWED_FULLSCREEN")) return 0;
    if (!lstrcmpiA(name, "COLOUR_BITS")) return f2_datei(teil, name, datei, weit) == 16 ? 16 : 32;
    return -1;
}

static int f2_antwort_weit(LPCWSTR teil, LPCWSTR name, LPCWSTR datei)
{
    char t[40], n[40];
    if (!teil || !name || lstrlenW(teil) > 39 || lstrlenW(name) > 39) return -1;
    wsprintfA(t, "%ls", teil);
    wsprintfA(n, "%ls", name);
    return f2_antwort(t, n, datei, TRUE);
}

static UINT WINAPI f2_GetPrivateProfileIntA(LPCSTR teil, LPCSTR name, INT sonst, LPCSTR datei)
{
    int wert = f2_antwort(teil, name, datei, FALSE);
    return wert >= 0 ? (UINT)wert : GetPrivateProfileIntA(teil, name, sonst, datei);
}

static DWORD WINAPI f2_GetPrivateProfileStringA(LPCSTR teil, LPCSTR name, LPCSTR sonst, LPSTR ziel, DWORD platz, LPCSTR datei)
{
    int wert = ziel && platz > 5 ? f2_antwort(teil, name, datei, FALSE) : -1;
    if (wert < 0) return GetPrivateProfileStringA(teil, name, sonst, ziel, platz, datei);
    return (DWORD)wsprintfA(ziel, "%d", wert);
}

static UINT WINAPI f2_GetPrivateProfileIntW(LPCWSTR teil, LPCWSTR name, INT sonst, LPCWSTR datei)
{
    int wert = f2_antwort_weit(teil, name, datei);
    return wert >= 0 ? (UINT)wert : GetPrivateProfileIntW(teil, name, sonst, datei);
}

static DWORD WINAPI f2_GetPrivateProfileStringW(LPCWSTR teil, LPCWSTR name, LPCWSTR sonst, LPWSTR ziel, DWORD platz, LPCWSTR datei)
{
    int wert = ziel && platz > 5 ? f2_antwort_weit(teil, name, datei) : -1;
    if (wert < 0) return GetPrivateProfileStringW(teil, name, sonst, ziel, platz, datei);
    return (DWORD)wsprintfW(ziel, L"%d", wert);
}

static BOOL f2_behalten(const char *teil, const char *name)
{
    return GROESSER && teil && name && !lstrcmpiA(teil, "MAIN") && f2_sfall("Mode") < 4
        && (!lstrcmpiA(name, "SCR_WIDTH") || !lstrcmpiA(name, "SCR_HEIGHT") || !lstrcmpiA(name, "SCALE_2X"));
}

static BOOL WINAPI f2_WritePrivateProfileStringA(LPCSTR teil, LPCSTR name, LPCSTR wert, LPCSTR datei)
{
    return f2_behalten(teil, name) ? TRUE : WritePrivateProfileStringA(teil, name, wert, datei);
}

static BOOL WINAPI f2_WritePrivateProfileStringW(LPCWSTR teil, LPCWSTR name, LPCWSTR wert, LPCWSTR datei)
{
    char t[40], n[40];
    if (teil && name && lstrlenW(teil) <= 39 && lstrlenW(name) <= 39) {
        wsprintfA(t, "%ls", teil);
        wsprintfA(n, "%ls", name);
        if (f2_behalten(t, n)) return TRUE;
    }
    return WritePrivateProfileStringW(teil, name, wert, datei);
}

static Ersatz f2_ersatz[] = {
    { "kernel32.dll", "WritePrivateProfileStringA", f2_WritePrivateProfileStringA },
    { "kernel32.dll", "WritePrivateProfileStringW", f2_WritePrivateProfileStringW },
    { "kernel32.dll", "GetPrivateProfileIntA", f2_GetPrivateProfileIntA },
    { "kernel32.dll", "GetPrivateProfileStringA", f2_GetPrivateProfileStringA },
    { "kernel32.dll", "GetPrivateProfileIntW", f2_GetPrivateProfileIntW },
    { "kernel32.dll", "GetPrivateProfileStringW", f2_GetPrivateProfileStringW },
};

static void f2_modul(HMODULE modul)
{
    char spiel[MAX_PATH], pfad[MAX_PATH], *a, *b;

    if (!modul || !GetModuleFileNameA(NULL, spiel, MAX_PATH) || !GetModuleFileNameA(modul, pfad, MAX_PATH)) return;
    a = strrchr(spiel, '\\');
    b = strrchr(pfad, '\\');
    if (!a || !b || (lstrcmpiA(b + 1, "f2_res.dll") && lstrcmpiA(b + 1, "ddraw.dll"))) return;
    *a = *b = 0;
    if (lstrcmpiA(spiel, pfad)) return;
    importe_tauschen(modul, f2_ersatz, ANZAHL(f2_ersatz));
}

typedef struct { ULONG f; const void *pfad, *name; void *anfang; ULONG groesse; } F2Geladen;
typedef VOID (CALLBACK *F2Melden_t)(ULONG, const F2Geladen *, void *);
typedef LONG (WINAPI *F2Anmelden_t)(ULONG, F2Melden_t, void *, void **);
typedef LONG (WINAPI *F2Abmelden_t)(void *);
static void *f2_anmeldung;

static VOID CALLBACK f2_geladen(ULONG grund, const F2Geladen *was, void *egal)
{
    if (grund == 1) f2_modul((HMODULE)was->anfang);
}

static void patch_maus_umbiegen(void)
{
    static BOOL fertig;
    F2Anmelden_t anmelden;

    if (fertig || !ist_fallout2()) return;
    fertig = TRUE;
    originale_suchen(f2_ersatz, ANZAHL(f2_ersatz));
    f2_modul(GetModuleHandleA("f2_res.dll"));
    f2_modul(GetModuleHandleA("ddraw.dll"));
    anmelden = (F2Anmelden_t)GetProcAddress(GetModuleHandleA("ntdll.dll"), "LdrRegisterDllNotification");
    if (anmelden) anmelden(0, f2_geladen, NULL, &f2_anmeldung);
}

#define F2_MENUE_FERTIG (*(volatile int *)0x519508)
#define F2_MENUE_VERSTECKT (*(volatile int *)0x614858)
#define F2_BLENDE_VON ((BYTE *)0x6639D0)
#define F2_FARBEN_JETZT ((BYTE *)0x673090)

static BOOL f2_bild_weglassen(void)
{
    static int stand;
    static BYTE vorher[768];
    BYTE *exe;
    int i;

    if (stand == 3) return FALSE;
    if (!stand) {
        exe = (BYTE *)GetModuleHandleA(NULL);
        stand = 3;
        if (!ist_fallout2() || exe != (BYTE *)0x400000
            || ((IMAGE_NT_HEADERS *)(exe + ((IMAGE_DOS_HEADER *)exe)->e_lfanew))->OptionalHeader.SizeOfImage < 0x2E0000
            || memcmp((void *)0x481A55, "\x83\x3D\x58\x48\x61\x00\x00", 7)
            || memcmp((void *)0x493B04, "\xB8\xD0\x39\x66\x00\x8B\x1D\xD0\x42\x66\x00", 11)) return FALSE;
        stand = 1;
    }
    if (!F2_MENUE_FERTIG || !F2_MENUE_VERSTECKT) {
        if (stand == 2) stand = 3;
        return FALSE;
    }
    if (stand == 1) {
        for (i = 0; i < 768 && !F2_BLENDE_VON[i]; i++);
        if (i == 768) { stand = 3; return FALSE; }
        memcpy(vorher, F2_FARBEN_JETZT, 768);
        memset(F2_BLENDE_VON, 0, 768);
        stand = 2;
    }
    if (!memcmp(vorher, F2_FARBEN_JETZT, 768)) return TRUE;
    stand = 3;
    return FALSE;
}

static void f2_aufraeumen(void)
{
    F2Abmelden_t abmelden = (F2Abmelden_t)GetProcAddress(GetModuleHandleA("ntdll.dll"), "LdrUnregisterDllNotification");
    if (f2_anmeldung && abmelden) abmelden(f2_anmeldung);
    f2_anmeldung = NULL;
}
