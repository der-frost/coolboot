#define CN_VOLLBILD(sys) (*((sys) + 0x12))
#define CN_JETZT(sys) ((int *)((sys) + 0x19))
#define CN_WUNSCH(sys) ((int *)((sys) + 0x21))
#define CN_BLICK(k) (*(double *)((k) + 0x16E))
#define CN_BREITE(k) (*(double *)((k) + 0xA9))
#define CN_FLACH(k) (*(DWORD *)((k) + 0x14E) & 0x10000)

typedef DWORD (__attribute__((fastcall)) *CnKamera_t)(BYTE *, DWORD, BYTE *, DWORD);
typedef DWORD (__attribute__((fastcall)) *CnEins_t)(BYTE *, DWORD, int *);
typedef DWORD (__attribute__((fastcall)) *CnNichts_t)(BYTE *, DWORD);
typedef DWORD (__attribute__((fastcall)) *CnRand_t)(BYTE *, DWORD, double, double, double, int, int);
typedef struct { int b, h; } CnGroesse;

static struct {
    CnGroesse gewaehlt;
    CnGroesse neu;
    CnGroesse soll;
    CnKamera_t kamera;
    CnEins_t waehlen, einstellungen;
    CnNichts_t raum;
    CnRand_t rand;
} cb;

static DWORD cn_dateigroesse(BYTE *dll)
{
    return ((IMAGE_NT_HEADERS *)(dll + ((IMAGE_DOS_HEADER *)dll)->e_lfanew))->OptionalHeader.SizeOfImage;
}

static BOOL cn_passt(BYTE *dll)
{
    return cn_dateigroesse(dll) >= 0x4D000 && !memcmp(dll + 0x24A80, "\xD9\x41\x57\xD8\x1D", 5)
        && !memcmp(dll + 0x27490, "\x83\xEC\x34\xA1", 4) && !memcmp(dll + 0x2909C, "\x88\x86\x2B\x01\x00\x00", 6);
}

static BYTE *cn_zeichner(void)
{
    static BYTE *dll;
    static BOOL passt;
    BYTE *da = (BYTE *)GetModuleHandleA("RenderD3D.dll");

    if (da != dll) {
        dll = da;
        passt = da && cn_passt(da);
    }
    return passt ? dll : NULL;
}

static BYTE *cn_system(void)
{
    BYTE *dll = cn_zeichner(), **wo, *s;

    if (!dll) return NULL;
    wo = *(BYTE ***)(dll + 0x35030);
    if (!wo || IsBadReadPtr(wo, 4)) return NULL;
    s = *wo;
    return s && !IsBadWritePtr(s, 0x37E9) ? s : NULL;
}

static const CnGroesse cn_vier_zu_drei[] = { { 512, 384 }, { 640, 480 }, { 800, 600 }, { 1024, 768 }, { 1280, 1024 }, { 1600, 1200 } };

static CnGroesse cn_runden(int breite)
{
    int i = 0;
    while (i < ANZAHL(cn_vier_zu_drei) - 1 && cn_vier_zu_drei[i].b < breite) i++;
    return cn_vier_zu_drei[i];
}

static BOOL cn_gleich(const int *g, CnGroesse s)
{
    return g[0] == s.b && g[1] == s.h;
}

static void cn_soll_rechnen(void)
{
    int b = cb.gewaehlt.b, h = cb.gewaehlt.h, breit = MulDiv(h, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)) & ~1, n;

    if (cb.kamera) {
        if (BREITBILD && breit > b) b = breit;
        if (GROESSER) {
            n = (h + ZEILEN_KLEIN / 2) / ZEILEN_KLEIN;
            if (n > 1) b -= b % (2 * n);
            wahl_rechnen(b, h);
            wahl.kb &= ~1;
            if (n > 1 && h % n == 0 && b / n >= 640 && h / n >= 480) {
                wahl.kb = b / n;
                wahl.kh = h / n;
            }
            if (!gr.kb) wahl_gilt();
            b = wahl.kb;
            h = wahl.kh;
        }
    }
    cb.soll.b = b;
    cb.soll.h = h;
}

static void cn_aufloesung(void)
{
    BYTE *sys = cn_system();
    int *jetzt, *wunsch;

    if (!sys || !CN_VOLLBILD(sys)) return;
    jetzt = CN_JETZT(sys);
    wunsch = CN_WUNSCH(sys);
    if (jetzt[0] != wunsch[0] || jetzt[1] != wunsch[1] || (cb.soll.b && cn_gleich(jetzt, cb.soll))) return;
    if (cb.neu.b) cb.gewaehlt = cb.neu;
    else if (!cb.soll.b || !cb.waehlen) cb.gewaehlt = cn_runden(jetzt[0]);
    cb.neu.b = 0;
    cn_soll_rechnen();
    jetzt[0] = wunsch[0] = cb.soll.b;
    jetzt[1] = wunsch[1] = cb.soll.h;
}

typedef UINT (WINAPI *CnZahl_t)(void *, UINT, DWORD);
typedef HRESULT (WINAPI *CnModus_t)(void *, UINT, DWORD, UINT, D3DDISPLAYMODE *);

static const CnGroesse cn_groessen[] = {
    { 640, 480 }, { 800, 600 }, { 1024, 768 }, { 1152, 864 }, { 1280, 720 }, { 1280, 960 }, { 1280, 1024 }, { 1366, 768 }, { 1440, 1080 },
    { 1600, 900 }, { 1600, 1200 }, { 1920, 1080 }, { 1920, 1440 }, { 2560, 1440 }, { 3840, 2160 },
};

static CnGroesse cn_dazu[ANZAHL(cn_groessen) + 1];
static int cn_anzahl;

static UINT WINAPI cn_GetAdapterModeCount(void *d3d, UINT adapter, DWORD format)
{
    CnZahl_t zaehlen = (CnZahl_t)original(d3d, D3D_GetAdapterModeCount);
    CnModus_t lesen = (CnModus_t)original(d3d, D3D_EnumAdapterModes);
    UINT anzahl = zaehlen(d3d, adapter, format), i;
    D3DDISPLAYMODE m;
    CnGroesse g;
    int k;

    cn_aufloesung();
    cn_anzahl = 0;
    if (!anzahl) return 0;
    for (k = 0; k <= ANZAHL(cn_groessen); k++) {
        g = k < ANZAHL(cn_groessen) ? cn_groessen[k] : cb.soll;
        if (!g.b) continue;
        for (i = 0; i < anzahl; i++) if (SUCCEEDED(lesen(d3d, adapter, format, i, &m)) && m.Width == g.b && m.Height == g.h) break;
        if (i < anzahl) continue;
        for (i = 0; i < cn_anzahl; i++) if (cn_dazu[i].b == g.b && cn_dazu[i].h == g.h) break;
        if (i == cn_anzahl) cn_dazu[cn_anzahl++] = g;
    }
    return anzahl + cn_anzahl;
}

static HRESULT WINAPI cn_EnumAdapterModes(void *d3d, UINT adapter, DWORD format, UINT nummer, D3DDISPLAYMODE *m)
{
    UINT anzahl = ((CnZahl_t)original(d3d, D3D_GetAdapterModeCount))(d3d, adapter, format);

    if (nummer < anzahl || !anzahl || !m) return ((CnModus_t)original(d3d, D3D_EnumAdapterModes))(d3d, adapter, format, nummer, m);
    nummer -= anzahl;
    if (nummer >= (UINT)cn_anzahl) return D3DERR_INVALIDCALL;
    m->Width = cn_dazu[nummer].b;
    m->Height = cn_dazu[nummer].h;
    m->RefreshRate = 60;
    m->Format = format;
    return S_OK;
}

#include "dxwrapper.h"

static DWORD __attribute__((fastcall)) cn_waehlen(BYTE *zeichner, DWORD leer, int *wunsch)
{
    BYTE *sys = cn_system();
    CnGroesse g = cn_runden(wunsch[0]);
    int neu[4];

    memcpy(neu, wunsch, sizeof(neu));
    if (sys && cb.soll.b && g.b == cb.gewaehlt.b && cn_gleich(CN_JETZT(sys), cb.soll)) {
        neu[0] = cb.soll.b;
        neu[1] = cb.soll.h;
    }
    cb.neu = g;
    return cb.waehlen(zeichner, leer, neu);
}

static DWORD __attribute__((fastcall)) cn_einstellungen(BYTE *menue, DWORD leer, int *angaben)
{
    DWORD ergebnis = cb.einstellungen(menue, leer, angaben);
    if (cb.soll.b && cn_gleich(angaben, cb.soll)) {
        angaben[0] = cb.gewaehlt.b;
        angaben[1] = cb.gewaehlt.h;
    }
    return ergebnis;
}

static double cn_weiten(BYTE *kamera)
{
    double alt = CN_BLICK(kamera), form;

    if (!BREITBILD || !cb.soll.b || CN_FLACH(kamera) || CN_BREITE(kamera) < 0.99 || !(alt > 0.0001) || !(alt < 3)) return 0;
    form = (double)cb.soll.b / cb.soll.h / (4.0 / 3);
    if (form < 1.001) return 0;
    CN_BLICK(kamera) = 2 * c_atan(c_tan(alt / 2) * form);
    return alt;
}

static DWORD __attribute__((fastcall)) cn_kamera(BYTE *zeichner, DWORD leer, BYTE *kamera, DWORD leeren)
{
    double alt = cn_weiten(kamera);
    DWORD ergebnis = cb.kamera(zeichner, leer, kamera, leeren);
    if (alt) CN_BLICK(kamera) = alt;
    return ergebnis;
}

static DWORD __attribute__((fastcall)) cn_kameraraum(BYTE *kamera, DWORD leer)
{
    double alt = cn_weiten(kamera);
    DWORD ergebnis = cb.raum(kamera, leer);
    if (alt) CN_BLICK(kamera) = alt;
    return ergebnis;
}

static DWORD __attribute__((fastcall)) cn_rand(BYTE *kamera, DWORD leer, double blick, double nah, double fern, int b, int h)
{
    double weit;
    DWORD ergebnis;

    CN_BLICK(kamera) = blick;
    if (!cn_weiten(kamera)) return cb.rand(kamera, leer, blick, nah, fern, b, h);
    weit = CN_BLICK(kamera);
    ergebnis = cb.rand(kamera, leer, weit, nah, fern, b, h);
    CN_BLICK(kamera) = blick;
    return ergebnis;
}

static void cn_zeichner_einbauen(void)
{
    static const int tabellen[] = { 0x351F8, 0x35D70 };
    BYTE *dll = cn_zeichner();
    int i;

    if (!dll || cb.kamera || (!BREITBILD && !GROESSER)) return;
    if (memcmp(dll + 0x26410, "\x55\x8B\xEC\x83\xE4\xF8\x6A\xFF\x68", 9) || memcmp(dll + 0x298D5, "\x8B\x00\x8B\x50\x19\x53\x56", 7)) return;
    for (i = 0; i < 2; i++) if (*(BYTE **)(dll + tabellen[i] + 0x30) != dll + 0x26410 || *(BYTE **)(dll + tabellen[i] + 0xC) != dll + 0x298D0) return;
    cb.kamera = (CnKamera_t)(dll + 0x26410);
    cb.waehlen = (CnEins_t)(dll + 0x298D0);
    for (i = 0; i < 2; i++) {
        zeiger_tauschen((void **)(dll + tabellen[i] + 0x30), cn_kamera);
        zeiger_tauschen((void **)(dll + tabellen[i] + 0xC), cn_waehlen);
    }
}

static void cn_spiel_einbauen(BYTE *dlc)
{
    static const int kameras[] = { 0x1F1184, 0x1F1AE8, 0x1FD728, 0x1FDB98, 0x201A28, 0x2030B8 };
    BYTE **platz = (BYTE **)(dlc + 0x1F5C68);
    int i;

    if (cb.kamera && *platz == dlc + 0x69EC0 && !memcmp(dlc + 0x69EC5, "\x8B\x08\x8B\x51\x45\x81\xEC\xA0\x00\x00\x00", 11)) {
        cb.einstellungen = (CnEins_t)*platz;
        zeiger_tauschen((void **)platz, cn_einstellungen);
    }
    if (cb.kamera && BREITBILD && !memcmp(dlc + 0x90570, "\x55\x8B\xEC\x83\xEC\x30\x56\x8B\xF1\xF6\x46\x3C\x80", 13)) {
        cb.raum = (CnNichts_t)(dlc + 0x90570);
        for (i = 0; i < ANZAHL(kameras); i++)
            if (*(BYTE **)(dlc + kameras[i]) == dlc + 0x90570) zeiger_tauschen((void **)(dlc + kameras[i]), cn_kameraraum);
    }
    if (cb.kamera && BREITBILD && !memcmp(dlc + 0x92040, "\x55\x8B\xEC\x81\xEC\x8C\x00\x00\x00\xDB\x45\x20\x56\x8B\xF1\xDC\x96\x56\x01\x00\x00", 21)) {
        cb.rand = (CnRand_t)(dlc + 0x92040);
        for (i = 0; i < ANZAHL(kameras); i++)
            if (*(BYTE **)(dlc + kameras[i] + 0x3D4) == dlc + 0x92040) zeiger_tauschen((void **)(dlc + kameras[i] + 0x3D4), cn_rand);
    }
    platz = (BYTE **)(dlc + 0x1F5050);
    if (INTRO_WEG && *platz == dlc + 0x610F0 && !memcmp(dlc + 0x610F0, "\x56\xE8\xBA\x55\x00\x00\xA1", 7) && !memcmp(dlc + 0x666B0, "\x51\xA1", 2))
        zeiger_tauschen((void **)platz, dlc + 0x666B0);
}

typedef HRESULT (WINAPI *CnStrom_t)(void *, UINT, void **, UINT *, UINT *);
typedef HRESULT (WINAPI *CnSperren_t)(void *, UINT, UINT, void **, DWORD);
typedef struct { DWORD Format, Type, Usage, Pool; UINT Size; DWORD FVF; } CnPuffer;
typedef HRESULT (WINAPI *CnPufferLesen_t)(void *, CnPuffer *);
enum { CN_GetTransform = 45, CN_GetStreamSource = 101, VB_Lock = 11, VB_Unlock = 12, VB_GetDesc = 13 };

static Matrix cn_matrix;

static double cn_daneben(double x)
{
    x = x - 0.5 - c_runden(x - 0.5);
    return x < 0 ? -x : x;
}

static BOOL cn_halber(const BYTE *ecken, int anzahl, UINT schritt, int ort, const Beschreibung *d)
{
    const float *uv;
    int i;
    if (anzahl < 3) return FALSE;
    if (anzahl > 12) anzahl = 12;
    for (i = 0; i < anzahl; i++) {
        uv = (const float *)(ecken + i * schritt + ort);
        if (cn_daneben(uv[0] * d->Width) > 0.05 || cn_daneben(uv[1] * d->Height) > 0.05) return FALSE;
    }
    return TRUE;
}

static BOOL cn_schrift_vorher(void *dev, const void *daten, UINT schritt, UINT ab, int anzahl)
{
    DWORD fvf = 0;
    void *t, *vb = NULL, *drin;
    UINT anfang = 0;
    Beschreibung d;
    CnPuffer p;
    Matrix m;
    double s, weg;
    BOOL ja = FALSE;
    int ort;

    if (!UMRECHNEN || FAILED(((Eins_t)METHODE(dev, DEV_GetFVF))(dev, &fvf)) || (fvf & 0x400E) != 2 || !(fvf >> 8 & 15) || fvf >> 16) return FALSE;
    if (tss_lesen(dev, 0, TSS_WELCHE) || tss_lesen(dev, 0, TSS_MATRIX) || !(t = textur_holen(dev))) return FALSE;
    if (((GetType_t)METHODE(t, 10))(t) == 3 && SUCCEEDED(((GetLevelDesc_t)METHODE(t, 17))(t, 0, &d)) && !(d.Usage & ZIEL) && ziel_gross(dev)) {
        ort = 12 + (fvf & 0x10 ? 12 : 0) + (fvf & 0x20 ? 4 : 0) + (fvf & 0x40 ? 4 : 0) + (fvf & 0x80 ? 4 : 0);
        if (daten) ja = cn_halber((const BYTE *)daten + ab * schritt, anzahl, schritt, ort, &d);
        else if (SUCCEEDED(((CnStrom_t)METHODE(dev, CN_GetStreamSource))(dev, 0, &vb, &anfang, &schritt)) && vb) {
            if (SUCCEEDED(((CnPufferLesen_t)METHODE(vb, VB_GetDesc))(vb, &p)) && (p.Usage & 0x200 || p.Pool)
                && SUCCEEDED(((CnSperren_t)METHODE(vb, VB_Lock))(vb, 0, 0, &drin, p.Usage & 0x200 ? 0x1000 : 0x800 ))) {
                if (anfang + (ab + 3) * schritt <= p.Size) {
                    if (anfang + (ab + anzahl) * schritt > p.Size) anzahl = 3;
                    ja = cn_halber((BYTE *)drin + anfang + ab * schritt, anzahl, schritt, ort, &d);
                }
                ((Freigeben_t)METHODE(vb, VB_Unlock))(vb);
            }
            loslassen(vb);
        }
    }
    loslassen(t);
    if (!ja || FAILED(((SetTransform_t)METHODE(dev, CN_GetTransform))(dev, TS_TEXTUR0, &cn_matrix))) return FALSE;
    s = (double)gr.gb / gr.kb;
    weg = gr.gb % gr.kb || gr.gh % gr.kh ? -0.498 : 0.5 / s - 0.5;
    m = einheit;
    m.m[2][0] = weg / d.Width;
    m.m[2][1] = weg / d.Height;
    ((SetTransform_t)METHODE(dev, DEV_SetTransform))(dev, TS_TEXTUR0, &m);
    tss_setzen(dev, 0, TSS_MATRIX, 2);
    return TRUE;
}

static void cn_schrift_nachher(void *dev, BOOL war)
{
    if (!war) return;
    tss_setzen(dev, 0, TSS_MATRIX, 0);
    ((SetTransform_t)METHODE(dev, DEV_SetTransform))(dev, TS_TEXTUR0, &cn_matrix);
}

static void cn_aufraeumen(void)
{
    char zeile[32], *wert, *rest;
    int g[2];
    DWORD laenge, n;
    HANDLE f;

    if (!cb.soll.b || (cb.soll.b == cb.gewaehlt.b && cb.soll.h == cb.gewaehlt.h) || !(laenge = ini_lesen())) return;
    wert = ini_wert("Resolution");
    rest = groesse_lesen(wert, &g[0], &g[1]);
    if (!rest || !cn_gleich(g, cb.soll)) return;
    f = ini_oeffnen(GENERIC_WRITE);
    if (f == INVALID_HANDLE_VALUE) return;
    wsprintfA(zeile, "%dx%d", cb.gewaehlt.b, cb.gewaehlt.h);
    WriteFile(f, ini_text, wert - ini_text, &n, NULL);
    WriteFile(f, zeile, strlen(zeile), &n, NULL);
    WriteFile(f, rest, laenge - (rest - ini_text), &n, NULL);
    SetEndOfFile(f);
    CloseHandle(f);
}
