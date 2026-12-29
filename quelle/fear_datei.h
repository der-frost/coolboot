enum { FD_ERSTES = 0x40000, FD_HOECHSTENS = 0x4000000 };

typedef struct { HANDLE datei; BYTE *puffer; DWORD platz, lang, ort; } FdDatei;

typedef HANDLE (WINAPI *FdOeffnen_t)(const char *, DWORD, DWORD, void *, DWORD, DWORD, HANDLE);
typedef BOOL (WINAPI *FdSchreiben_t)(HANDLE, const void *, DWORD, DWORD *, void *);
typedef BOOL (WINAPI *FdSprung_t)(HANDLE, LONGLONG, LONGLONG *, DWORD);
typedef BOOL (WINAPI *FdGroesse_t)(HANDLE, LONGLONG *);
typedef BOOL (WINAPI *FdEins_t)(HANDLE);
typedef DWORD (WINAPI *FdSprungAlt_t)(HANDLE, LONG, LONG *, DWORD);
typedef DWORD (WINAPI *FdGroesseAlt_t)(HANDLE, DWORD *);
typedef BOOL (WINAPI *FdAngaben_t)(HANDLE, void *);
typedef BOOL (WINAPI *FdDoppelt_t)(HANDLE, HANDLE, HANDLE, HANDLE *, DWORD, BOOL, DWORD);

static HANDLE WINAPI fd_CreateFileA(const char *, DWORD, DWORD, void *, DWORD, DWORD, HANDLE);
static BOOL WINAPI fd_WriteFile(HANDLE, const void *, DWORD, DWORD *, void *);
static BOOL WINAPI fd_SetFilePointerEx(HANDLE, LONGLONG, LONGLONG *, DWORD);
static BOOL WINAPI fd_GetFileSizeEx(HANDLE, LONGLONG *);
static BOOL WINAPI fd_CloseHandle(HANDLE);
static DWORD WINAPI fd_SetFilePointer(HANDLE, LONG, LONG *, DWORD);
static DWORD WINAPI fd_GetFileSize(HANDLE, DWORD *);
static BOOL WINAPI fd_SetEndOfFile(HANDLE);
static BOOL WINAPI fd_FlushFileBuffers(HANDLE);
static BOOL WINAPI fd_GetFileInformationByHandle(HANDLE, void *);
static BOOL WINAPI fd_DuplicateHandle(HANDLE, HANDLE, HANDLE, HANDLE *, DWORD, BOOL, DWORD);

static Ersatz fd_ersatz[] = {
    { "kernel32.dll", "CreateFileA", fd_CreateFileA },
    { "kernel32.dll", "WriteFile", fd_WriteFile },
    { "kernel32.dll", "SetFilePointerEx", fd_SetFilePointerEx },
    { "kernel32.dll", "GetFileSizeEx", fd_GetFileSizeEx },
    { "kernel32.dll", "CloseHandle", fd_CloseHandle },
    { "kernel32.dll", "SetFilePointer", fd_SetFilePointer },
    { "kernel32.dll", "GetFileSize", fd_GetFileSize },
    { "kernel32.dll", "SetEndOfFile", fd_SetEndOfFile },
    { "kernel32.dll", "FlushFileBuffers", fd_FlushFileBuffers },
    { "kernel32.dll", "GetFileInformationByHandle", fd_GetFileInformationByHandle },
    { "kernel32.dll", "DuplicateHandle", fd_DuplicateHandle },
};

static FdDatei fd_dateien[4];
static volatile LONG fd_offen;
static CRITICAL_SECTION fd_sperre;

static FdDatei *fd_suchen(HANDLE datei)
{
    int i;
    for (i = 0; i < ANZAHL(fd_dateien); i++) if (fd_dateien[i].puffer && fd_dateien[i].datei == datei) return &fd_dateien[i];
    return NULL;
}

static BOOL fd_springen(HANDLE datei, DWORD ort)
{
    return SetFilePointer(datei, ort, NULL, FILE_BEGIN) == ort;
}

static BOOL fd_direkt(FdDatei *d)
{
    HANDLE datei = d->datei;
    BYTE *puffer = d->puffer;
    DWORD geschrieben = 0, fehler = 0;
    BOOL gut = fd_springen(datei, 0);

    if (gut && d->lang) gut = WriteFile(datei, puffer, d->lang, &geschrieben, NULL) && geschrieben == d->lang;
    if (!gut) fehler = GetLastError();
    if (fd_springen(datei, gut ? d->lang : geschrieben)) SetEndOfFile(datei);
    fd_springen(datei, d->ort);
    HeapFree(GetProcessHeap(), 0, puffer);
    memset(d, 0, sizeof(*d));
    InterlockedDecrement(&fd_offen);
    if (fehler) SetLastError(fehler);
    return gut;
}

static BOOL fd_platz(FdDatei *d, DWORD bedarf)
{
    DWORD platz = d->platz;
    BYTE *puffer;
    if (bedarf <= platz) return TRUE;
    if (bedarf > FD_HOECHSTENS) return FALSE;
    while (platz < bedarf) platz *= 2;
    puffer = HeapReAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, d->puffer, platz);
    if (!puffer) return FALSE;
    d->puffer = puffer;
    if (!fd_springen(d->datei, platz) || !SetEndOfFile(d->datei)) return FALSE;
    d->platz = platz;
    return TRUE;
}

static BOOL fd_spielstand(const char *name)
{
    int lang = name ? strlen(name) : 0;
    return lang > 4 && !_stricmp(name + lang - 4, ".sav");
}

static HANDLE WINAPI fd_CreateFileA(const char *name, DWORD zugriff, DWORD teilen, void *schutz, DWORD wie, DWORD art, HANDLE vorlage)
{
    FdOeffnen_t alt = (FdOeffnen_t)fd_ersatz[0].alt;
    HANDLE datei;
    int i;

    if (fd_offen) {
        EnterCriticalSection(&fd_sperre);
        for (i = 0; i < ANZAHL(fd_dateien); i++) if (fd_dateien[i].puffer) fd_direkt(&fd_dateien[i]);
        LeaveCriticalSection(&fd_sperre);
    }
    datei = alt(name, zugriff, teilen, schutz, wie, art, vorlage);
    if (datei == INVALID_HANDLE_VALUE || zugriff != GENERIC_WRITE || wie != CREATE_ALWAYS || (art & FILE_FLAG_OVERLAPPED) || !fd_spielstand(name)) return datei;
    i = GetLastError();
    EnterCriticalSection(&fd_sperre);
    {
        FdDatei *d = NULL;
        int k;
        for (k = 0; k < ANZAHL(fd_dateien) && !d; k++) if (!fd_dateien[k].puffer) d = &fd_dateien[k];
        if (d) {
            d->puffer = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, FD_ERSTES);
            if (d->puffer) {
                d->datei = datei;
                d->platz = FD_ERSTES;
                d->lang = d->ort = 0;
                InterlockedIncrement(&fd_offen);
                if (!fd_springen(datei, FD_ERSTES) || !SetEndOfFile(datei)) fd_direkt(d);
            }
        }
    }
    LeaveCriticalSection(&fd_sperre);
    SetLastError(i);
    return datei;
}

static BOOL WINAPI fd_WriteFile(HANDLE datei, const void *was, DWORD lang, DWORD *geschrieben, void *spaeter)
{
    FdSchreiben_t alt = (FdSchreiben_t)fd_ersatz[1].alt;
    FdDatei *d;

    if (!fd_offen) return alt(datei, was, lang, geschrieben, spaeter);
    EnterCriticalSection(&fd_sperre);
    d = fd_suchen(datei);
    if (d) {
        DWORD ende = d->ort + lang;
        if (!spaeter && geschrieben && ende >= d->ort && fd_platz(d, ende)) {
            memcpy(d->puffer + d->ort, was, lang);
            d->ort = ende;
            if (lang && ende > d->lang) d->lang = ende;
            *geschrieben = lang;
            LeaveCriticalSection(&fd_sperre);
            return TRUE;
        }
        if (!fd_direkt(d)) {
            LeaveCriticalSection(&fd_sperre);
            if (geschrieben) *geschrieben = 0;
            return FALSE;
        }
    }
    LeaveCriticalSection(&fd_sperre);
    return alt(datei, was, lang, geschrieben, spaeter);
}

static BOOL WINAPI fd_SetFilePointerEx(HANDLE datei, LONGLONG weit, LONGLONG *neu, DWORD von)
{
    FdSprung_t alt = (FdSprung_t)fd_ersatz[2].alt;
    FdDatei *d;

    if (!fd_offen) return alt(datei, weit, neu, von);
    EnterCriticalSection(&fd_sperre);
    d = fd_suchen(datei);
    if (d) {
        LONGLONG ziel = weit;
        if (von == FILE_CURRENT) ziel += d->ort;
        if (von == FILE_END) ziel += d->lang;
        if (von <= FILE_END && ziel >= 0 && ziel <= FD_HOECHSTENS) {
            d->ort = (DWORD)ziel;
            if (neu) *neu = ziel;
            LeaveCriticalSection(&fd_sperre);
            return TRUE;
        }
        fd_direkt(d);
    }
    LeaveCriticalSection(&fd_sperre);
    return alt(datei, weit, neu, von);
}

static BOOL WINAPI fd_GetFileSizeEx(HANDLE datei, LONGLONG *lang)
{
    FdGroesse_t alt = (FdGroesse_t)fd_ersatz[3].alt;
    FdDatei *d;
    if (!fd_offen || !lang) return alt(datei, lang);
    EnterCriticalSection(&fd_sperre);
    d = fd_suchen(datei);
    if (d) *lang = d->lang;
    LeaveCriticalSection(&fd_sperre);
    return d ? TRUE : alt(datei, lang);
}

static BOOL fd_fertig(HANDLE datei)
{
    FdDatei *d;
    BOOL gut = TRUE;
    if (!fd_offen) return TRUE;
    EnterCriticalSection(&fd_sperre);
    d = fd_suchen(datei);
    if (d) gut = fd_direkt(d);
    LeaveCriticalSection(&fd_sperre);
    return gut;
}

static BOOL WINAPI fd_CloseHandle(HANDLE datei)
{
    BOOL gut = fd_fertig(datei);
    return ((FdEins_t)fd_ersatz[4].alt)(datei) && gut;
}

static DWORD WINAPI fd_SetFilePointer(HANDLE datei, LONG weit, LONG *hoch, DWORD von)
{
    fd_fertig(datei);
    return ((FdSprungAlt_t)fd_ersatz[5].alt)(datei, weit, hoch, von);
}

static DWORD WINAPI fd_GetFileSize(HANDLE datei, DWORD *hoch)
{
    fd_fertig(datei);
    return ((FdGroesseAlt_t)fd_ersatz[6].alt)(datei, hoch);
}

static BOOL WINAPI fd_SetEndOfFile(HANDLE datei)
{
    BOOL gut = fd_fertig(datei);
    return ((FdEins_t)fd_ersatz[7].alt)(datei) && gut;
}

static BOOL WINAPI fd_FlushFileBuffers(HANDLE datei)
{
    BOOL gut = fd_fertig(datei);
    return ((FdEins_t)fd_ersatz[8].alt)(datei) && gut;
}

static BOOL WINAPI fd_GetFileInformationByHandle(HANDLE datei, void *angaben)
{
    fd_fertig(datei);
    return ((FdAngaben_t)fd_ersatz[9].alt)(datei, angaben);
}

static BOOL WINAPI fd_DuplicateHandle(HANDLE von, HANDLE datei, HANDLE nach, HANDLE *neu, DWORD zugriff, BOOL erben, DWORD art)
{
    fd_fertig(datei);
    return ((FdDoppelt_t)fd_ersatz[10].alt)(von, datei, nach, neu, zugriff, erben, art);
}

static void fear_dateien(void)
{
    static BOOL bereit;
    int i;
    if (!bereit) {
        InitializeCriticalSection(&fd_sperre);
        bereit = TRUE;
    }
    originale_suchen(fd_ersatz, ANZAHL(fd_ersatz));
    for (i = 0; i < ANZAHL(fd_ersatz); i++) if (!fd_ersatz[i].alt) return;
    importe_tauschen(GetModuleHandleA(NULL), fd_ersatz, ANZAHL(fd_ersatz));
}

static void fear_aufraeumen(void)
{
    int i;
    for (i = 0; i < ANZAHL(fd_dateien); i++) if (fd_dateien[i].puffer) fd_direkt(&fd_dateien[i]);
}

enum { FD_VERGLEICH = 0x10DDB0, FD_LANG = 24 };

static BOOL fd_ist_vergleich(const BYTE *b)
{
    int i;
    if (b[FD_LANG - 6] != 0x0F || b[FD_LANG - 5] != 0x85) return FALSE;
    for (i = 0; i < FD_LANG - 11; i++) if (b[i] == 0xB8 && *(DWORD *)(b + i + 1) == 0xAAAAAAAB && b[i + 5] == 0xF7) return TRUE;
    return FALSE;
}

static void fear_breitbild(BYTE *dll, DWORD groesse)
{
    static const BYTE nichts[6] = { 0x90, 0x90, 0x90, 0x90, 0x90, 0x90 };
    BYTE *b = dll + FD_VERGLEICH;
    DWORD schutz;
    if (groesse < FD_VERGLEICH + FD_LANG || !fd_ist_vergleich(b)) return;
    if (!VirtualProtect(b, FD_LANG, PAGE_EXECUTE_READWRITE, &schutz)) return;
    memcpy(b + FD_LANG - 6, nichts, 6);
    VirtualProtect(b, FD_LANG, schutz, &schutz);
    FlushInstructionCache(GetCurrentProcess(), b, FD_LANG);
}

static int fear_teil(void)
{
    static int antwort = -1;
    char pfad[MAX_PATH] = "", *p;
    if (antwort < 0) {
        GetModuleFileNameA(NULL, pfad, MAX_PATH - 1);
        p = strrchr(pfad, '\\');
        antwort = !p ? 0 : !_stricmp(p + 1, "FEARXP.exe") ? 1 : !_stricmp(p + 1, "FEARXP2.exe") ? 2 : 0;
    }
    return antwort;
}

static BOOL fear_ist_xp(void) { return fear_teil() == 1; }
