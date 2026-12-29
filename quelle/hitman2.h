static const DWORD h2_sprung[] = { 0x197F7, 0x18767, 0x19827 };

ZWISCHENSTOPP(h2_groesse, 0)
{
    int *g = (int *)(r->edx + 0x64);
    if (!(BYTE)r->eax || !gr.kb || g[0] != wahl.gb || g[1] != wahl.gh) return;
    g[0] = wahl.kb;
    g[1] = wahl.kh;
}

static void h2_aendern(BYTE *dll)
{
    IMAGE_NT_HEADERS *kopf = (IMAGE_NT_HEADERS *)(dll + ((IMAGE_DOS_HEADER *)dll)->e_lfanew);
    BYTE neu[6] = { 0xE9, 0x06, 0x01, 0, 0, 0x90 };
    int i;
    for (i = 0; i < ANZAHL(h2_sprung); i++) {
        BYTE *ort = dll + h2_sprung[i];
        if (h2_sprung[i] + 6 > kopf->OptionalHeader.SizeOfImage || memcmp(ort, "\x0F\x84\x05\x01\x00\x00", 6)) continue;
        if (gr.kb) {
            h2_groesse_danach = (DWORD)ort + 6 + 0x105;
            *(DWORD *)(neu + 1) = (DWORD)h2_groesse_hier - (DWORD)ort - 5;
        }
        exe_schreiben(ort, neu, 6);
    }
}

static void hitman2_einbauen(void)
{
    BYTE *dll = ist_hitman2() ? (BYTE *)GetModuleHandleA("RenderD3D.dll") : NULL;
    if (dll) h2_aendern(dll);
}

typedef struct { USHORT bytes, platz; WCHAR *text; } H2Text;
typedef struct { ULONG leer; const H2Text *pfad, *name; void *ort; ULONG groesse; } H2Geladen;
typedef void (CALLBACK *H2Bescheid_t)(ULONG, const H2Geladen *, void *);
typedef LONG (WINAPI *H2Anmelden_t)(ULONG, H2Bescheid_t, void *, void **);

static void CALLBACK h2_geladen(ULONG grund, const H2Geladen *neu, void *leer)
{
    if (grund == 1 && neu->name->bytes == 26 && !_wcsnicmp(neu->name->text, L"RenderD3D.dll", 13)) h2_aendern((BYTE *)neu->ort);
}

static void hitman2_mithoeren(void)
{
    static void *kennung;
    H2Anmelden_t anmelden;
    if (kennung || !ist_hitman2()) return;
    anmelden = (H2Anmelden_t)GetProcAddress(GetModuleHandleA("ntdll.dll"), "LdrRegisterDllNotification");
    if (anmelden) anmelden(0, h2_geladen, NULL, &kennung);
}
