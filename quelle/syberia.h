#ifdef SPIEL_SYBERIA
#define SY_SPIELDLL "Syberia.dll"

static DWORD cn_dateigroesse(BYTE *dll)
{
    return ((IMAGE_NT_HEADERS *)(dll + ((IMAGE_DOS_HEADER *)dll)->e_lfanew))->OptionalHeader.SizeOfImage;
}

#include "dxwrapper.h"
#else
#define SY_SPIELDLL "Syberia2.dll"
#endif

static RECT sy_wunsch;
static BOOL sy_verschoben;

typedef struct { DWORD groesse, art, bytes, frei; void *format; GUID raum; } SyTon;
typedef HRESULT (WINAPI *SyTonAnlegen_t)(void *, void **, void *);
typedef HRESULT (WINAPI *SyTonStufe_t)(void *, HWND, DWORD);
typedef HRESULT (WINAPI *SyTonPuffer_t)(void *, SyTon *, void **, void *);
typedef HRESULT (WINAPI *SyTonSperren_t)(void *, DWORD, DWORD, void **, DWORD *, void **, DWORD *, DWORD);
typedef HRESULT (WINAPI *SyTonFrei_t)(void *, void *, DWORD, void *, DWORD);
typedef HRESULT (WINAPI *SyTonAb_t)(void *, DWORD, DWORD, DWORD);

static void sy_stummer_ton(HWND h)
{
    static const WORD format[9] = { 1, 1, 22050, 0, 44100, 0, 2, 16, 0 };
    static BOOL fertig;
    HMODULE dll = GetModuleHandleA("dsound.dll");
    SyTonAnlegen_t anlegen;
    SyTon t;
    void *ds = NULL, *ton = NULL, *a = NULL, *b = NULL;
    DWORD an = 0, bn = 0;

    if (fertig || !dll || !h) return;
    fertig = TRUE;
    anlegen = (SyTonAnlegen_t)export_suchen(dll, "DirectSoundCreate");
    if (!anlegen || FAILED(anlegen(NULL, &ds, NULL)) || !ds) return;
    memset(&t, 0, sizeof(t));
    t.groesse = 36;
    t.art = 0x8000;
    t.bytes = 44100;
    t.format = (void *)format;
    if (SUCCEEDED(((SyTonStufe_t)METHODE(ds, 6))(ds, h, 1)) && SUCCEEDED(((SyTonPuffer_t)METHODE(ds, 3))(ds, &t, &ton, NULL)) && ton
        && SUCCEEDED(((SyTonSperren_t)METHODE(ton, 11))(ton, 0, t.bytes, &a, &an, &b, &bn, 0))) {
        memset(a, 0, an);
        if (b) memset(b, 0, bn);
        ((SyTonFrei_t)METHODE(ton, 19))(ton, a, an, b, bn);
        if (SUCCEEDED(((SyTonAb_t)METHODE(ton, 12))(ton, 0, 0, 1))) return;
    }
    if (ton) ((DiOhne_t)METHODE(ton, DI_Release))(ton);
    ((DiOhne_t)METHODE(ds, DI_Release))(ds);
}

static HWND WINAPI neu_SetParent(HWND h, HWND eltern)
{
    HWND bisher = GetAncestor(h, GA_PARENT);

#ifdef SPIEL_SYBERIA2
    if (!eltern && h && !s2_vollbild && ist_syberia()) {
        s2_vollbild = TRUE;
        sy_stummer_ton(GetAncestor(h, GA_ROOT));
    }
#endif
    if (!eltern && h && GetAncestor(h, GA_ROOT) != h && ist_syberia()) {
        sy_bildfenster = h;
        sy_verschoben = FALSE;
        sy_stummer_ton(GetAncestor(h, GA_ROOT));
        SetWindowPos(h, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOACTIVATE);
        return bisher;
    }
    if (h && h == sy_bildfenster) {
        sy_bildfenster = NULL;
        if (sy_verschoben) MoveWindow(h, sy_wunsch.left, sy_wunsch.top, sy_wunsch.right, sy_wunsch.bottom, TRUE);
        if (eltern == bisher) return NULL;
    }
    return SetParent(h, eltern);
}

static BOOL syberia_lage(HWND h, int x, int y, int b, int hoch)
{
    if (!h || h != sy_bildfenster) return FALSE;
    SetRect(&sy_wunsch, x, y, b, hoch);
    sy_verschoben = TRUE;
    return TRUE;
}

static BOOL sy_woanders(void)
{
    return park.fenster || !im_vordergrund();
}

static BOOL sy_maus_draussen(void)
{
    RECT bild = z.sicht;
    POINT p;

    if (sy_woanders() || !GetCursorPos(&p)) return TRUE;
    OffsetRect(&bild, z.schirm.left, z.schirm.top);
    return !PtInRect(&bild, p) || GetAncestor(WindowFromPoint(p), GA_ROOT) != z.fenster;
}

static BOOL syberia_maus_lesen(POINT *p)
{
    static POINT zuletzt;
    static BOOL war_drin = TRUE;
    BOOL drin;

    if (!z.aktiv || park.fenster || !p) return FALSE;
    drin = !sy_maus_draussen();
    if ((drin || war_drin) && im_vordergrund() && GetCursorPos(p)) {
        zu_spiel(p);
        zuletzt = *p;
    }
    else *p = zuletzt;
    war_drin = drin;
    return TRUE;
}

static BOOL syberia_zeiger(void)
{
    BOOL pfeil = sy_maus_draussen();
    zeiger_zeigen(pfeil);
    SetCursor(pfeil ? LoadCursorA(NULL, (LPCSTR)IDC_ARROW) : NULL);
    return TRUE;
}

static BOOL syberia_meldung(UINT meldung, WPARAM w)
{
    return ((meldung == WM_ACTIVATEAPP && !w) || (meldung == WM_ACTIVATE && LOWORD(w) == WA_INACTIVE) || meldung == WM_KILLFOCUS) && ist_syberia();
}

typedef HRESULT (WINAPI *SyStand_t)(void *, DWORD, void *);
typedef HRESULT (WINAPI *SyDaten_t)(void *, DWORD, BYTE *, DWORD *, DWORD);

static void *sy_geteilt[8];
static int sy_anzahl;

static BOOL sy_bekannt(void *dev)
{
    int i;
    for (i = 0; i < sy_anzahl; i++) if (sy_geteilt[i] == dev) return TRUE;
    return FALSE;
}

static HRESULT sy_teilen(void *dev, HWND h)
{
    HRESULT hr = ((DiStufe_t)original(dev, DI_SetCooperativeLevel))(dev, h, STUFE_GETEILT | 8 );
    if (!sy_bekannt(dev) && sy_anzahl < ANZAHL(sy_geteilt)) sy_geteilt[sy_anzahl++] = dev;
    return hr;
}

static HRESULT WINAPI sy_SetCooperativeLevel(void *dev, HWND h, DWORD wunsch)
{
    int art = geraet_art(dev);
    if (GetAncestor(h, GA_ROOT)) h = GetAncestor(h, GA_ROOT);
    if (art == ART_MAUS || art == ART_TASTATUR) return sy_teilen(dev, h);
    return ((DiStufe_t)original(dev, DI_SetCooperativeLevel))(dev, h, wunsch);
}

static void sy_nachtragen(void *dev)
{
    if (!z.aktiv || sy_bekannt(dev)) return;
    ((DiOhne_t)METHODE(dev, DI_Unacquire))(dev);
    sy_teilen(dev, z.fenster);
    ((DiOhne_t)METHODE(dev, DI_Acquire))(dev);
}

static HRESULT WINAPI sy_GetDeviceState(void *dev, DWORD groesse, void *daten)
{
    static BYTE vorher[8];
    BOOL maus = groesse == 16 || groesse == 20;
    HRESULT hr;
    BYTE *knoepfe = (BYTE *)daten + 12;
    DWORD i;

    if (maus || groesse == 256) sy_nachtragen(dev);
    hr = ((SyStand_t)original(dev, DI_GetDeviceState))(dev, groesse, daten);
    if (FAILED(hr) || !daten || !z.aktiv) return hr;
    if (groesse == 256 && sy_woanders()) memset(daten, 0, 256);
    if (!maus) return hr;
    if (sy_maus_draussen()) {
        memset(daten, 0, 12);
        for (i = 0; i < groesse - 12; i++) knoepfe[i] &= vorher[i];
    }
    memcpy(vorher, knoepfe, groesse - 12);
    return hr;
}

static HRESULT WINAPI sy_GetDeviceData(void *dev, DWORD groesse, BYTE *daten, DWORD *anzahl, DWORD f)
{
    HRESULT hr;
    DWORD i, n = 0;

    sy_nachtragen(dev);
    hr = ((SyDaten_t)original(dev, DI_GetDeviceData))(dev, groesse, daten, anzahl, f);
    if (FAILED(hr) || !daten || !anzahl || !z.aktiv || !sy_woanders()) return hr;
    for (i = 0; i < *anzahl; i++) {
        if (*(DWORD *)(daten + i * groesse + 4) & 0x80) continue;
        if (n != i) memcpy(daten + n * groesse, daten + i * groesse, groesse);
        n++;
    }
    *anzahl = n;
    return hr;
}

static void alte_eingabe_umbiegen(void)
{
    typedef HRESULT (WINAPI *Anlegen)(HINSTANCE, DWORD, void **, void *);
    typedef HRESULT (WINAPI *Geraet)(void *, const GUID *, void **, void *);
    static const GUID maus = { 0x6F1D2B60, 0xD5A0, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };
    static BOOL fertig;
    HMODULE dll = GetModuleHandleA("dinput.dll");
    Anlegen anlegen;
    void *di = NULL, *dev = NULL;

    if (fertig || !dll || !ist_syberia()) return;
    fertig = TRUE;
    anlegen = (Anlegen)export_suchen(dll, "DirectInputCreateA");
    if (!anlegen || FAILED(anlegen(GetModuleHandleA(NULL), 0x700, &di, NULL)) || !di) return;
    if (SUCCEEDED(((Geraet)METHODE(di, 3))(di, &maus, &dev, NULL)) && dev) {
        methode_tauschen(dev, DI_SetCooperativeLevel, sy_SetCooperativeLevel, FALSE);
        methode_tauschen(dev, DI_GetDeviceState, sy_GetDeviceState, FALSE);
        methode_tauschen(dev, DI_GetDeviceData, sy_GetDeviceData, FALSE);
        ((DiOhne_t)METHODE(dev, DI_Release))(dev);
    }
    ((DiOhne_t)METHODE(di, DI_Release))(di);
}

#ifdef SPIEL_SYBERIA

typedef UINT (WINAPI *SyZahl_t)(void *, UINT, DWORD);
typedef HRESULT (WINAPI *SyModus_t)(void *, UINT, DWORD, UINT, D3DDISPLAYMODE *);

static const struct { int b, h; } sy_groessen[] = { { 640, 480 }, { 800, 600 }, { 1024, 768 } };
static int sy_fehlt[ANZAHL(sy_groessen)], sy_fehlen;

static UINT WINAPI sy_GetAdapterModeCount(void *d3d, UINT adapter, DWORD format)
{
    SyModus_t lesen = (SyModus_t)original(d3d, D3D_EnumAdapterModes);
    UINT anzahl = ((SyZahl_t)original(d3d, D3D_GetAdapterModeCount))(d3d, adapter, format), i;
    D3DDISPLAYMODE m;
    int k;

    sy_fehlen = 0;
    if (!anzahl) return 0;
    for (k = 0; k < ANZAHL(sy_groessen); k++) {
        for (i = 0; i < anzahl; i++) if (SUCCEEDED(lesen(d3d, adapter, format, i, &m)) && m.Width == sy_groessen[k].b && m.Height == sy_groessen[k].h) break;
        if (i == anzahl) sy_fehlt[sy_fehlen++] = k;
    }
    return anzahl + sy_fehlen;
}

static HRESULT WINAPI sy_EnumAdapterModes(void *d3d, UINT adapter, DWORD format, UINT nummer, D3DDISPLAYMODE *m)
{
    UINT anzahl = ((SyZahl_t)original(d3d, D3D_GetAdapterModeCount))(d3d, adapter, format);

    if (nummer < anzahl || !anzahl || !m) return ((SyModus_t)original(d3d, D3D_EnumAdapterModes))(d3d, adapter, format, nummer, m);
    nummer -= anzahl;
    if (nummer >= (UINT)sy_fehlen) return D3DERR_INVALIDCALL;
    m->Width = sy_groessen[sy_fehlt[nummer]].b;
    m->Height = sy_groessen[sy_fehlt[nummer]].h;
    m->RefreshRate = 60;
    m->Format = format;
    return S_OK;
}

#endif

static void syberia_nachsehen(void)
{
    static int bisher;
    int da;
    sy_stummer_ton(z.fenster);
    da = 1 | (GetModuleHandleA("Dx5InputManager.dll") ? 2 : 0) | (GetModuleHandleA(SY_SPIELDLL) ? 4 : 0);
    if (da == bisher) return;
    bisher = da;
    umbiegen();
}

#ifdef SPIEL_SYBERIA
static void syberia_einbauen(void *d3d)
{
    if (!ist_syberia()) return;
    cn_schirm_schuetzen();
    methode_tauschen(d3d, D3D_GetAdapterModeCount, sy_GetAdapterModeCount, FALSE);
    methode_tauschen(d3d, D3D_EnumAdapterModes, sy_EnumAdapterModes, FALSE);
    umbiegen();
}
#else
#include "syberia2.h"
#endif
