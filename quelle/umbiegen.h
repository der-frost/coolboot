typedef struct { const char *dll, *name; void *neu, *alt; } Ersatz;

static Ersatz *spiel_ersatz;
static int spiel_anzahl;

static HMODULE auslassen;

static FARPROC WINAPI neu_GetProcAddress(HMODULE m, LPCSTR name)
{
    FARPROC gefunden = GetProcAddress(m, name);
    int i;
    for (i = 0; gefunden && i < spiel_anzahl; i++)
        if ((void *)gefunden == spiel_ersatz[i].alt) return (FARPROC)spiel_ersatz[i].neu;
    return gefunden;
}

static void zeiger_tauschen(void **stelle, void *neu)
{
    DWORD schutz;
    if (!VirtualProtect(stelle, sizeof(void *), PAGE_EXECUTE_READWRITE, &schutz)) return;
    *stelle = neu;
    VirtualProtect(stelle, sizeof(void *), schutz, &schutz);
}

static void originale_suchen(Ersatz *ersatz, int anzahl)
{
    int i;
    for (i = 0; i < anzahl; i++)
        if (!ersatz[i].alt) ersatz[i].alt = (void *)GetProcAddress(GetModuleHandleA(ersatz[i].dll), ersatz[i].name);
}

static void importe_tauschen(HMODULE modul, const Ersatz *ersatz, int anzahl)
{
    BYTE *b = (BYTE *)modul;
    IMAGE_NT_HEADERS *kopf = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    DWORD ort = kopf->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
    DWORD ende = kopf->OptionalHeader.SizeOfImage - 64;
    IMAGE_IMPORT_DESCRIPTOR *d;

    if (!ort) return;
    for (d = (IMAGE_IMPORT_DESCRIPTOR *)(b + ort); d->Name && d->FirstThunk; d++) {
        void **adresse = (void **)(b + d->FirstThunk);
        ULONG_PTR *name = *(DWORD *)d && *(DWORD *)d < ende ? (ULONG_PTR *)(b + *(DWORD *)d) : NULL;
        const char *dll = (const char *)(b + d->Name);
        int i, k;

        for (i = 0; adresse[i]; i++)
            for (k = 0; k < anzahl; k++) {
                BOOL gleich = adresse[i] == ersatz[k].alt;
                if (!gleich && name && name[i] && name[i] < ende)
                    gleich = !lstrcmpiA(dll, ersatz[k].dll) && !strcmp((char *)(b + name[i] + 2), ersatz[k].name);
                if (gleich && adresse[i] != ersatz[k].neu) {
                    zeiger_tauschen(&adresse[i], ersatz[k].neu);
                    break;
                }
            }
    }
}

static void spiel_umbiegen(Ersatz *ersatz, int anzahl)
{
    typedef BOOL (WINAPI *Auflisten)(HANDLE, HMODULE *, DWORD, DWORD *);
    Auflisten auflisten = (Auflisten)GetProcAddress(GetModuleHandleA("kernel32.dll"), "K32EnumProcessModules");
    HMODULE module[512];
    WCHAR ordner[MAX_PATH], pfad[MAX_PATH];
    WCHAR *ende;
    DWORD bytes = 0, i;

    originale_suchen(ersatz, anzahl);
    spiel_ersatz = ersatz;
    spiel_anzahl = anzahl;

    if (!GetModuleFileNameW(NULL, ordner, MAX_PATH)) return;
    ende = wcsrchr(ordner, L'\\');
    if (!ende) return;
    ende[1] = 0;

    if (!auflisten || !auflisten(GetCurrentProcess(), module, sizeof(module), &bytes)) {
        module[0] = GetModuleHandleA(NULL);
        bytes = sizeof(HMODULE);
    }
    if (bytes > sizeof(module)) bytes = sizeof(module);
    for (i = 0; i < bytes / sizeof(HMODULE); i++)
        if (module[i] != (HMODULE)eigene_dll && module[i] != auslassen && GetModuleFileNameW(module[i], pfad, MAX_PATH)
            && !_wcsnicmp(pfad, ordner, wcslen(ordner)))
            importe_tauschen(module[i], ersatz, anzahl);
}
