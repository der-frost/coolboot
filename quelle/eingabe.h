#define DI_Release 2
#define DI_GetCapabilities 3
#define DI_Acquire 7
#define DI_Unacquire 8
#define DI_GetDeviceState 9
#define DI_GetDeviceData 10
#define DI_SetCooperativeLevel 13

#define STUFE_EXKLUSIV 1
#define STUFE_GETEILT 2
#define STUFE_VORN 4
#define STUFE_OHNE_WINTASTE 16

#define ART_MAUS 0x12
#define ART_TASTATUR 0x13

typedef HRESULT (WINAPI *DiOhne_t)(void *);
typedef HRESULT (WINAPI *DiZeiger_t)(void *, void *);
typedef HRESULT (WINAPI *DiStufe_t)(void *, HWND, DWORD);

static struct { void *dev; int art; HWND fenster; DWORD wunsch, ist; } geraete[16];
static int anzahl_geraete;

static void *alte_maus;
#ifdef MIT_FALLOUT
static void *alte_tabelle;
#endif

static BOOL maus_benutzt(void)
{
    return alte_maus || maus_angemeldet();
}

static int geraet_suchen(void *dev)
{
    int i;
    for (i = 0; i < anzahl_geraete; i++) if (geraete[i].dev == dev) return i;
    return -1;
}

static int geraet_art(void *dev)
{
    DWORD werte[11];
    memset(werte, 0, sizeof(werte));
    werte[0] = sizeof(werte);
    if (FAILED(((DiZeiger_t)METHODE(dev, DI_GetCapabilities))(dev, werte))) return 0;
    werte[2] &= 0xFF;
    return (int)(werte[2] == 2 || werte[2] == 3 ? werte[2] + 0x10 : werte[2]);
}

static int geraet_merken(void *dev, int art, HWND fenster, DWORD wunsch, DWORD ist)
{
    int i = geraet_suchen(dev);
    if (art != ART_MAUS && art != ART_TASTATUR) return -1;
    if (i < 0) {
        if (anzahl_geraete == ANZAHL(geraete)) return -1;
        i = anzahl_geraete++;
    }
    geraete[i].dev = dev;
    geraete[i].art = art;
    geraete[i].fenster = fenster;
    geraete[i].wunsch = wunsch;
    geraete[i].ist = ist;
    return i;
}

static DWORD stufe_jetzt(int art, DWORD wunsch)
{
    if (!z.aktiv || (art != ART_MAUS && art != ART_TASTATUR) || !(wunsch & (STUFE_EXKLUSIV | STUFE_OHNE_WINTASTE))) return wunsch;
    return (wunsch & ~(STUFE_EXKLUSIV | STUFE_OHNE_WINTASTE)) | STUFE_GETEILT;
}

static void stufe_anpassen(int i)
{
    DWORD soll = stufe_jetzt(geraete[i].art, geraete[i].wunsch);
    if (soll == geraete[i].ist) return;
    if (SUCCEEDED(((DiStufe_t)original(geraete[i].dev, DI_SetCooperativeLevel))(geraete[i].dev, geraete[i].fenster, soll))) geraete[i].ist = soll;
}

static HRESULT WINAPI neu_SetCooperativeLevel(void *dev, HWND fenster, DWORD wunsch)
{
    int art = geraet_art(dev);
    DWORD soll = stufe_jetzt(art, wunsch);
    HRESULT hr = ((DiStufe_t)original(dev, DI_SetCooperativeLevel))(dev, fenster, soll);
    if (SUCCEEDED(hr)) geraet_merken(dev, art, fenster, wunsch, soll);
    return hr;
}

static HRESULT WINAPI neu_Acquire(void *dev)
{
    int i = geraet_suchen(dev);
    HRESULT hr;
    if (i < 0 && z.aktiv && (sperre_maus || sperre_tastatur)) {
        int art = geraet_art(dev);
        if (art == ART_MAUS && sperre_maus) i = geraet_merken(dev, art, z.fenster, STUFE_EXKLUSIV | STUFE_VORN, STUFE_EXKLUSIV | STUFE_VORN);
        if (art == ART_TASTATUR && sperre_tastatur)
            i = geraet_merken(dev, art, z.fenster, STUFE_GETEILT | STUFE_VORN | STUFE_OHNE_WINTASTE, STUFE_GETEILT | STUFE_VORN | STUFE_OHNE_WINTASTE);
    }
    if (i >= 0) stufe_anpassen(i);
    hr = ((DiOhne_t)original(dev, DI_Acquire))(dev);
#ifdef MIT_FALLOUT
    if (SUCCEEDED(hr) && i >= 0 && geraete[i].art == ART_MAUS && *(void **)dev == alte_tabelle) alte_maus = dev;
#endif
    return hr;
}

#ifdef MIT_FALLOUT
static HRESULT WINAPI neu_Unacquire(void *dev)
{
    if (dev == alte_maus) alte_maus = NULL;
    return ((DiOhne_t)original(dev, DI_Unacquire))(dev);
}
#endif

static HRESULT WINAPI neu_DiRelease(void *dev)
{
    HRESULT uebrig = ((DiOhne_t)original(dev, DI_Release))(dev);
    int i = uebrig ? -1 : geraet_suchen(dev);
    if (i >= 0) geraete[i] = geraete[--anzahl_geraete];
    if (!uebrig && dev == alte_maus) alte_maus = NULL;
    return uebrig;
}

static void eingabe_anpassen(void)
{
    int i;
    for (i = 0; i < anzahl_geraete; i++) {
        void *dev = geraete[i].dev;
        BOOL benutzt;
        if (stufe_jetzt(geraete[i].art, geraete[i].wunsch) == geraete[i].ist) continue;
        benutzt = ((DiOhne_t)METHODE(dev, DI_Unacquire))(dev) == S_OK;
        stufe_anpassen(i);
        if (benutzt) ((DiOhne_t)original(dev, DI_Acquire))(dev);
    }
}

#ifdef SPIEL_METRO
static BOOL metro_passt(void);
static HRESULT WINAPI neu_GetDeviceData(void *dev, DWORD groesse, void *daten, DWORD *anzahl, DWORD f);
#endif

#ifdef SPIEL_ABSOLUTION
static HRESULT WINAPI abs_GetDeviceState(void *dev, DWORD groesse, void *daten);
#endif

#ifdef SPIEL_MAFIA
static HRESULT WINAPI mf_GetDeviceState(void *dev, DWORD groesse, void *daten);
#endif

#ifdef MIT_GLACIER
static BOOL h2_maus_draussen(void);
#ifdef SPIEL_BLOODMONEY
static void bp_mausstand(BYTE *daten, DWORD knoepfe);
#endif

static void maus_nachtragen(void *dev)
{
    if (!z.aktiv || geraet_suchen(dev) >= 0) return;
    if (geraet_merken(dev, geraet_art(dev), z.fenster, STUFE_EXKLUSIV | STUFE_VORN, STUFE_EXKLUSIV | STUFE_VORN) >= 0) eingabe_anpassen();
}

#ifdef SPIEL_HITMAN2
static BOOL h2_klick_holt(void)
{
    static BOOL holt = TRUE;
    static DWORD oben_um;
    BOOL unten;
    if (!z.aktiv) return FALSE;
    if (!im_vordergrund()) {
        holt = TRUE;
        oben_um = 0;
        return TRUE;
    }
    if (!holt) return FALSE;
    unten = GetAsyncKeyState(VK_LBUTTON) < 0 || GetAsyncKeyState(VK_RBUTTON) < 0 || GetAsyncKeyState(VK_MBUTTON) < 0;
    if (unten) oben_um = 0;
    else if (!oben_um) oben_um = GetTickCount() | 1;
    else if (GetTickCount() - oben_um + 1 > 50) holt = FALSE;
    return holt;
}
#endif

static HRESULT WINAPI neu_GetDeviceState(void *dev, DWORD groesse, void *daten)
{
    typedef HRESULT (WINAPI *DiStand_t)(void *, DWORD, void *);
    static BYTE vorher[8];
    HRESULT hr = ((DiStand_t)original(dev, DI_GetDeviceState))(dev, groesse, daten);
    BYTE *knoepfe = (BYTE *)daten + 12;
    DWORD i;

    if (FAILED(hr) || !daten || (groesse != 16 && groesse != 20)) return hr;
    if (ist_blood_money()) maus_nachtragen(dev);
    if (h2_maus_draussen()) {
        memset(daten, 0, 12);
        for (i = 0; i < groesse - 12; i++) knoepfe[i] &= vorher[i];
    }
#ifdef SPIEL_HITMAN2
    if (h2_klick_holt()) memset(knoepfe, 0, groesse - 12);
#endif
    memcpy(vorher, knoepfe, groesse - 12);
    if (ist_blood_money()) bp_mausstand((BYTE *)daten, groesse - 12);
    return hr;
}
#endif

static void eingabe_einhaengen(void *di, BOOL alt)
{
    typedef HRESULT (WINAPI *Geraet)(void *, const GUID *, void **, void *);
    static const GUID maus = { 0x6F1D2B60, 0xD5A0, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };
    void *dev = NULL;

#ifdef SPIEL_FEAR
    fear_geraete(di);
#endif
    if (SUCCEEDED(((Geraet)METHODE(di, 3))(di, &maus, &dev, NULL)) && dev) {
        methode_tauschen(dev, DI_Release, neu_DiRelease, FALSE);
        methode_tauschen(dev, DI_Acquire, neu_Acquire, FALSE);
        methode_tauschen(dev, DI_SetCooperativeLevel, neu_SetCooperativeLevel, FALSE);
#ifdef SPIEL_METRO
        if (metro_passt()) methode_tauschen(dev, DI_GetDeviceData, neu_GetDeviceData, FALSE);
#endif
#ifdef SPIEL_ABSOLUTION
        methode_tauschen(dev, DI_GetDeviceState, abs_GetDeviceState, FALSE);
#endif
#ifdef SPIEL_MAFIA
        if (ist_mafia()) methode_tauschen(dev, DI_GetDeviceState, mf_GetDeviceState, FALSE);
#endif
#ifdef MIT_GLACIER
        if (ist_hitman2() || ist_blood_money()) methode_tauschen(dev, DI_GetDeviceState, neu_GetDeviceState, FALSE);
#endif
#ifdef MIT_FALLOUT
        if (alt) {
            alte_tabelle = *(void **)dev;
            methode_tauschen(dev, DI_Unacquire, neu_Unacquire, FALSE);
        }
#endif
        ((DiOhne_t)METHODE(dev, DI_Release))(dev);
    }
    ((DiOhne_t)METHODE(di, DI_Release))(di);
}

#ifdef MIT_FALLOUT
static void alte_eingabe_umbiegen(void)
{
    typedef HRESULT (WINAPI *Anlegen)(HINSTANCE, DWORD, void **, void *);
    static BOOL fertig;
    HMODULE dll = GetModuleHandleA("dinput.dll");
    Anlegen anlegen;
    void *di = NULL;

#ifdef SPIEL_FALLOUT2
    if (fertig || !dll || !ist_fallout2()) return;
#else
    if (fertig || !dll || !aufloesungspatch()) return;
#endif
    fertig = TRUE;
    anlegen = (Anlegen)export_suchen(dll, "DirectInputCreateA");
    if (anlegen && SUCCEEDED(anlegen(GetModuleHandleA(NULL), 0x300, &di, NULL)) && di) eingabe_einhaengen(di, TRUE);
}
#endif

static void eingabe_umbiegen(void)
{
    typedef HRESULT (WINAPI *Anlegen)(HINSTANCE, DWORD, const GUID *, void **, void *);
    static const GUID fassungen[] = {
        { 0xBF798030, 0x483A, 0x4DA2, { 0xAA, 0x99, 0x5D, 0x64, 0xED, 0x36, 0x97, 0x00 } },
        { 0xBF798031, 0x483A, 0x4DA2, { 0xAA, 0x99, 0x5D, 0x64, 0xED, 0x36, 0x97, 0x00 } } };
    static BOOL fertig;
    HMODULE dll = GetModuleHandleA("dinput8.dll");
    Anlegen anlegen;
    int i;

    alte_eingabe_umbiegen();
    if (fertig || !dll) return;
    fertig = TRUE;
    anlegen = (Anlegen)export_suchen(dll, "DirectInput8Create");
    for (i = 0; anlegen && i < ANZAHL(fassungen); i++) {
        void *di = NULL;
        if (SUCCEEDED(anlegen(GetModuleHandleA(NULL), 0x800, &fassungen[i], &di, NULL)) && di) eingabe_einhaengen(di, FALSE);
    }
}

static BOOL maus_verlangt(void)
{
    int i;
    for (i = 0; i < anzahl_geraete; i++) if (geraete[i].art == ART_MAUS && (geraete[i].wunsch & STUFE_EXKLUSIV)) return TRUE;
    return FALSE;
}
