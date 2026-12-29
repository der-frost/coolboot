#define METRO_BILD     0xA168F0
#define METRO_FENSTER  0xA16915
#define METRO_FORM     0xA18434
#define METRO_EINGABE  0xA153EC
#define METRO_HAKEN    0xA14F6C
#define METRO_RECHNEN  0x84183F
#define METRO_SPIEL    0x6D12D0
#define METRO_UMSEHEN  0x727110
#define METRO_ABHOLEN  0x8061F0
#define METRO_SCHLUCKEN 0x85A5D0

static volatile LONG metro_spielt, metro_mit_maus;
static volatile DWORD metro_gefragt_um;

static BOOL metro_passt(void)
{
    static int passt = -1;
    BYTE *exe = (BYTE *)GetModuleHandleA(NULL);

    if (passt < 0)
        passt = spiel_schaltet_selbst() && exe == (BYTE *)0x400000
             && ((IMAGE_NT_HEADERS *)(exe + ((IMAGE_DOS_HEADER *)exe)->e_lfanew))->OptionalHeader.SizeOfImage > METRO_FORM + 4 - 0x400000
             && !memcmp((void *)METRO_RECHNEN, "\x55\x8B\xEC\x51\x51\x8A\x4E\x25\x84\xC9\x8B\x46\x04\x53\x57\x8B\x3E\x89\x7E\x08", 20)
             && !memcmp((void *)METRO_SPIEL, "\xA1\x84\x4F\xA1\x00\x83\xB8\xC4\x00\x00\x00\x05\x56\x8B\xF1\x73\x0F", 17)
             && !memcmp((void *)METRO_UMSEHEN, "\x51\x80\x3D\x7C\x82\xA1\x00\x00\x57\x8B\xF9\x74\x0D\x80\x3D\x7D\x82\xA1\x00\x00", 20)
             && !memcmp((void *)METRO_ABHOLEN, "\x8B\x86\x08\x06\x00\x00\x85\xC0\x75\x10\x39\x86\x0C\x06\x00\x00", 16)
             && !memcmp((void *)METRO_SCHLUCKEN, "\x8B\x44\x24\x04\x85\xC0\x75\x4E\x8B\x4C\x24\x08\x8D\x81\x00\xFF", 16);
    return passt;
}

static void metro_bild_richten(void)
{
    float *form = (float *)(METRO_BILD + 0x18);
    if (!metro_passt() || !z.aktiv || *(volatile BYTE *)METRO_FENSTER) return;
    form[0] = form[1] = (float)z.breite / z.hoehe;
    form[2] = 1;
}

static void metro_tasten_freigeben(void)
{
    static HHOOK zuletzt;
    HHOOK haken = metro_passt() ? *(HHOOK volatile *)METRO_HAKEN : NULL;
    if (!haken || haken == zuletzt) return;
    zuletzt = haken;
    UnhookWindowsHookEx(haken);
}

static HRESULT WINAPI neu_GetDeviceData(void *dev, DWORD groesse, void *daten, DWORD *anzahl, DWORD f)
{
    typedef HRESULT (WINAPI *DiDaten_t)(void *, DWORD, void *, DWORD *, DWORD);
    static float rest;
    HRESULT hr = ((DiDaten_t)original(dev, DI_GetDeviceData))(dev, groesse, daten, anzahl, f);
    BYTE *eingabe = *(BYTE **)METRO_EINGABE;
    DWORD i, *d;
    float mal;
    int empfaenger;

    if (!z.aktiv || !eingabe || *(void **)(eingabe + 0x600) != dev) return hr;
    empfaenger = *(int *)(eingabe + 0x5C8);
    metro_spielt = empfaenger > 0 && (**(DWORD ***)(*(BYTE **)(eingabe + 0x5C0) + empfaenger * 8 - 8))[3] == METRO_SPIEL;
    metro_gefragt_um = GetTickCount();
    if (FAILED(hr) || !daten || !anzahl || (f & 1 ) || !metro_spielt) return hr;

    mal = *(float *)METRO_FORM;
    if (!(mal >= 1 && mal <= 4)) mal = (float)z.breite / z.hoehe;
    for (i = 0; i < *anzahl; i++) {
        d = (DWORD *)((BYTE *)daten + i * groesse);
        if (d[0] != 0 && d[0] != 4) continue;
        metro_mit_maus = TRUE;
        if (d[0] == 0) continue;
        rest += (int)d[1] * mal;
        d[1] = (int)rest;
        rest -= (int)d[1];
    }
    return hr;
}

static void maus_halten_metro(void)
{
    if (!metro_passt()) return;
    im_bild_halten(metro_spielt && metro_mit_maus && GetTickCount() - metro_gefragt_um < 1000);
}
