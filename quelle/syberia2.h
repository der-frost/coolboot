static HWND s2_hauptfenster(HWND h, HWND fokus)
{
    HWND oben = h ? GetAncestor(h, GA_ROOT) : NULL;
    if (oben && (oben != h || !IsWindow(fokus))) return oben;
    return IsWindow(fokus) ? GetAncestor(fokus, GA_ROOT) : h;
}

#define D3D_CheckDeviceMultiSampleType 11
#define DEV_GetRenderTargetData 32

typedef HRESULT (WINAPI *S2Stufen_t)(void *, UINT, DWORD, DWORD, BOOL, DWORD, DWORD *);
typedef struct { DWORD Format, Type, Usage, Pool, MultiSampleType, MultiSampleQuality; UINT Width, Height; } S2Flaeche;
typedef HRESULT (WINAPI *S2Angaben_t)(void *, S2Flaeche *);
typedef HRESULT (WINAPI *S2Ziel_t)(void *, UINT, UINT, DWORD, DWORD, DWORD, BOOL, void **, HANDLE *);
typedef HRESULT (WINAPI *S2Lesen_t)(void *, void *, void *);
typedef HRESULT (WINAPI *S2Hinein_t)(void *, void *, const RECT *, void *, const POINT *);
typedef HRESULT (WINAPI *S2Kopie_t)(void *, void *, const RECT *, void *, const RECT *, DWORD);
typedef ULONG (WINAPI *S2Weg_t)(void *);

static DWORD s2_stufe;

static void s2_stufe_waehlen(void *d3d, UINT adapter, DWORD art, const D3DPRESENT_PARAMETERS *pp)
{
    static const DWORD stufen[] = { 8, 4, 2 };
    S2Stufen_t geht = (S2Stufen_t)METHODE(d3d, D3D_CheckDeviceMultiSampleType);
    int i;

    s2_stufe = 0;
    if (!KANTEN || (pp->Flags & 1 )) return;
    for (i = 0; i < ANZAHL(stufen) && !s2_stufe; i++) {
        if (FAILED(geht(d3d, adapter, art, pp->BackBufferFormat, TRUE, stufen[i], NULL))) continue;
        if (pp->EnableAutoDepthStencil && FAILED(geht(d3d, adapter, art, pp->AutoDepthStencilFormat, TRUE, stufen[i], NULL))) continue;
        s2_stufe = stufen[i];
    }
}

static void s2_kanten(D3DPRESENT_PARAMETERS *pp)
{
    if (!s2_stufe) return;
    pp->MultiSampleType = s2_stufe;
    pp->MultiSampleQuality = 0;
    pp->SwapEffect = D3DSWAPEFFECT_DISCARD;
    z.ausschnitte = FALSE;
}

static BOOL s2_ohne_kanten(D3DPRESENT_PARAMETERS *pp)
{
    if (!s2_stufe) return FALSE;
    s2_stufe = 0;
    pp->MultiSampleType = 0;
    return TRUE;
}

static void *s2_zwischenflaeche(void *dev, void *flaeche, S2Flaeche *d)
{
    void *neu = NULL;
    if (!flaeche || FAILED(((S2Angaben_t)METHODE(flaeche, 12))(flaeche, d)) || !d->MultiSampleType) return NULL;
    if (FAILED(((S2Ziel_t)METHODE(dev, DEV_CreateRenderTarget))(dev, d->Width, d->Height, d->Format, 0, 0, FALSE, &neu, NULL))) return NULL;
    return neu;
}

static HRESULT WINAPI s2_GetRenderTargetData(void *dev, void *von, void *nach)
{
    S2Lesen_t alt = (S2Lesen_t)original(dev, DEV_GetRenderTargetData);
    S2Flaeche d;
    void *einfach = s2_zwischenflaeche(dev, von, &d);
    HRESULT hr;

    if (!einfach) return alt(dev, von, nach);
    hr = ((S2Kopie_t)METHODE(dev, DEV_StretchRect))(dev, von, NULL, einfach, NULL, 0);
    if (SUCCEEDED(hr)) hr = alt(dev, einfach, nach);
    ((S2Weg_t)METHODE(einfach, 2))(einfach);
    return hr;
}

static HRESULT WINAPI s2_UpdateSurface(void *dev, void *von, const RECT *teil, void *nach, const POINT *ecke)
{
    S2Hinein_t alt = (S2Hinein_t)original(dev, DEV_UpdateSurface);
    S2Flaeche d, q;
    void *einfach = s2_zwischenflaeche(dev, nach, &d);
    RECT r;
    HRESULT hr;

    if (!einfach) return alt(dev, von, teil, nach, ecke);
    hr = ((S2Angaben_t)METHODE(von, 12))(von, &q);
    if (teil) r = *teil;
    else SetRect(&r, 0, 0, q.Width, q.Height);
    OffsetRect(&r, (ecke ? ecke->x : 0) - r.left, (ecke ? ecke->y : 0) - r.top);
    if (SUCCEEDED(hr)) hr = alt(dev, von, teil, einfach, ecke);
    if (SUCCEEDED(hr)) hr = ((S2Kopie_t)METHODE(dev, DEV_StretchRect))(dev, einfach, &r, nach, &r, 0);
    ((S2Weg_t)METHODE(einfach, 2))(einfach);
    return hr;
}

typedef UINT (WINAPI *S2Zahl_t)(void *, UINT, DWORD);
typedef HRESULT (WINAPI *S2Modus_t)(void *, UINT, DWORD, UINT, D3DDISPLAYMODE *);

static const struct { int b, h; } s2_groessen[] = { { 640, 480 }, { 800, 600 }, { 1024, 768 } };
static struct { DWORD format; UINT echte; int fehlen, fehlt[ANZAHL(s2_groessen)]; } s2_modi[8];

static int s2_modi_suchen(void *d3d, UINT adapter, DWORD format)
{
    S2Modus_t lesen = (S2Modus_t)original(d3d, D3D_EnumAdapterModes);
    D3DDISPLAYMODE m;
    UINT n;
    int i, k;

    for (i = 0; i < ANZAHL(s2_modi) && s2_modi[i].format; i++) if (s2_modi[i].format == format) return i;
    if (i == ANZAHL(s2_modi)) return -1;
    s2_modi[i].format = format;
    s2_modi[i].echte = ((S2Zahl_t)original(d3d, D3D_GetAdapterModeCount))(d3d, adapter, format);
    for (k = 0; s2_modi[i].echte && k < ANZAHL(s2_groessen); k++) {
        for (n = 0; n < s2_modi[i].echte; n++) if (SUCCEEDED(lesen(d3d, adapter, format, n, &m)) && m.Width == s2_groessen[k].b && m.Height == s2_groessen[k].h) break;
        if (n == s2_modi[i].echte) s2_modi[i].fehlt[s2_modi[i].fehlen++] = k;
    }
    return i;
}

static UINT WINAPI s2_GetAdapterModeCount(void *d3d, UINT adapter, DWORD format)
{
    int i = adapter ? -1 : s2_modi_suchen(d3d, adapter, format);
    if (i < 0) return ((S2Zahl_t)original(d3d, D3D_GetAdapterModeCount))(d3d, adapter, format);
    return s2_modi[i].echte + s2_modi[i].fehlen;
}

static HRESULT WINAPI s2_EnumAdapterModes(void *d3d, UINT adapter, DWORD format, UINT nummer, D3DDISPLAYMODE *m)
{
    int i = adapter ? -1 : s2_modi_suchen(d3d, adapter, format), k;

    if (i < 0 || !m || nummer < s2_modi[i].echte || nummer >= s2_modi[i].echte + s2_modi[i].fehlen)
        return ((S2Modus_t)original(d3d, D3D_EnumAdapterModes))(d3d, adapter, format, nummer, m);
    k = s2_modi[i].fehlt[nummer - s2_modi[i].echte];
    m->Width = s2_groessen[k].b;
    m->Height = s2_groessen[k].h;
    m->RefreshRate = 60;
    m->Format = format;
    return S_OK;
}

#define D3D_CheckDeviceType 9
typedef HRESULT (WINAPI *S2Art_t)(void *, UINT, DWORD, DWORD, DWORD, BOOL);

static HRESULT WINAPI s2_CheckDeviceType(void *d3d, UINT adapter, DWORD art, DWORD schirm, DWORD bild, BOOL im_fenster)
{
    if (!im_fenster && s2_vollbild && bild >= 23 && bild <= 25 ) return D3DERR_NOTAVAILABLE;
    return ((S2Art_t)original(d3d, D3D_CheckDeviceType))(d3d, adapter, art, schirm, bild, im_fenster);
}

static const char s2_sprachen[][3] = { "AL", "AN", "ES", "FR", "IT" };
#define S2_ENGLISCH 1

static BOOL s2_eingetragen(void)
{
    typedef LONG (WINAPI *Oeffnen_t)(HKEY, LPCSTR, DWORD, DWORD, HKEY *);
    typedef LONG (WINAPI *Lesen_t)(HKEY, LPCSTR, DWORD *, DWORD *, BYTE *, DWORD *);
    typedef LONG (WINAPI *Zu_t)(HKEY);
    HMODULE dll = LoadLibraryA("advapi32.dll");
    Oeffnen_t oeffnen = dll ? (Oeffnen_t)GetProcAddress(dll, "RegOpenKeyExA") : NULL;
    Lesen_t lesen = dll ? (Lesen_t)GetProcAddress(dll, "RegQueryValueExA") : NULL;
    Zu_t zu = dll ? (Zu_t)GetProcAddress(dll, "RegCloseKey") : NULL;
    HKEY k;
    BOOL da;

    if (!oeffnen || !lesen || !zu || oeffnen(HKEY_LOCAL_MACHINE, "Software\\Microids\\Syberia DVD", 0, KEY_QUERY_VALUE, &k)) return FALSE;
    da = !lesen(k, "Language", NULL, NULL, NULL, NULL);
    zu(k);
    return da;
}

static DWORD s2_spur_lesen(void)
{
    static const char suche[] = "\0ID_Language";
    WCHAR pfad[MAX_PATH + 24], *ende;
    HANDLE datei;
    DWORD groesse, gelesen = 0, spur = S2_ENGLISCH, i;
    char *inhalt;
    int k;

    i = GetModuleFileNameW(NULL, pfad, MAX_PATH);
    if (!i || i >= MAX_PATH || !(ende = wcsrchr(pfad, L'\\'))) return spur;
    wcscpy(ende + 1, L"Data\\string.dat");
    datei = CreateFileW(pfad, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    if (datei == INVALID_HANDLE_VALUE) return spur;
    groesse = GetFileSize(datei, NULL);
    inhalt = groesse > sizeof(suche) + 3 && groesse < 0x1000000 ? HeapAlloc(GetProcessHeap(), 0, groesse) : NULL;
    if (inhalt && ReadFile(datei, inhalt, groesse, &gelesen, NULL)) {
        for (i = 0; i + sizeof(suche) + 3 <= gelesen; i++) {
            if (memcmp(inhalt + i, suche, sizeof(suche))) continue;
            for (k = 0; k < ANZAHL(s2_sprachen); k++) if (!memcmp(inhalt + i + sizeof(suche), s2_sprachen[k], 3)) spur = k;
            break;
        }
    }
    if (inhalt) HeapFree(GetProcessHeap(), 0, inhalt);
    CloseHandle(datei);
    return spur;
}

static void WINAPI s2_BinkSetSoundTrack(DWORD anzahl, DWORD *spuren)
{
    typedef void (WINAPI *Spur_t)(DWORD, DWORD *);
    static DWORD unsere;
    static BOOL fertig;
    Spur_t alt = (Spur_t)echte_adresse("binkw32.dll", "_BinkSetSoundTrack@8");

    if (anzahl == 1 && spuren && *spuren == S2_ENGLISCH) {
        if (!fertig) unsere = s2_eingetragen() ? S2_ENGLISCH : s2_spur_lesen();
        fertig = TRUE;
        spuren = &unsere;
    }
    if (alt) alt(anzahl, spuren);
}

static void syberia_einbauen(void *d3d)
{
    if (!ist_syberia()) return;
    methode_tauschen(d3d, D3D_GetAdapterModeCount, s2_GetAdapterModeCount, FALSE);
    methode_tauschen(d3d, D3D_EnumAdapterModes, s2_EnumAdapterModes, FALSE);
    methode_tauschen(d3d, D3D_CheckDeviceType, s2_CheckDeviceType, FALSE);
    umbiegen();
}
