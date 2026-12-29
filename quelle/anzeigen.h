#define AUFLOESUNG_TEXT 0x75B058
#define ZEILEN_KLEIN 540
#define ZEILEN_GENUG 600

typedef struct { DWORD X, Y, Width, Height; float MinZ, MaxZ; } Sicht;
typedef struct { WORD strom, ort; BYTE art, weg, zweck, nummer; } Element;

typedef HRESULT (WINAPI *Ansicht_t)(void *, Sicht *);
typedef HRESULT (WINAPI *Leeren_t)(void *, DWORD, const RECT *, DWORD, DWORD, float, DWORD);
typedef HRESULT (WINAPI *Strecken_t)(void *, void *, const RECT *, void *, const RECT *, DWORD);
typedef HRESULT (WINAPI *Hochladen_t)(void *, void *, const RECT *, void *, const POINT *);
typedef HRESULT (WINAPI *FlaecheAnlegen_t)(void *, UINT, UINT, DWORD, DWORD, DWORD, BOOL, void **, HANDLE *);
typedef HRESULT (WINAPI *FlaecheHolen_t)(void *, void **);
typedef HRESULT (WINAPI *ZielHolen_t)(void *, DWORD, void **);
typedef HRESULT (WINAPI *FlaecheLesen_t)(void *, Beschreibung *);
typedef HRESULT (WINAPI *Eins_t)(void *, void *);
typedef HRESULT (WINAPI *Bauen_t)(void *, const void *, void **);
typedef HRESULT (WINAPI *Zahlen_t)(void *, UINT, const float *, UINT);

enum { FL_GetDesc = 12, TEX_GetLevelDesc = 17, TEX_GetSurfaceLevel = 18 };
enum { ZIEL = 1, TIEFE = 2, LINEAR = 2, TSS_WELCHE = 11 };

static void loslassen(void *o)
{
    if (o) ((Freigeben_t)METHODE(o, 2))(o);
}

#ifdef SPIEL_CODENAME
#define INI_NAME L"Hitman.ini"
#define DAVOR "dxwrapper.dll"
#else
#define INI_NAME L"HitmanContracts.ini"
#define DAVOR "d3d8.dll"
#endif

static char ini_text[65536];

static HANDLE ini_oeffnen(DWORD zugriff)
{
    static WCHAR pfad[MAX_PATH + 32];
    WCHAR *ende;
    if (!GetModuleFileNameW(NULL, pfad, MAX_PATH) || !(ende = wcsrchr(pfad, L'\\'))) return INVALID_HANDLE_VALUE;
    wcscpy(ende + 1, ist_hitman2() ? L"Hitman2.ini" : INI_NAME);
    return CreateFileW(pfad, zugriff, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
}

static DWORD ini_lesen(void)
{
    DWORD laenge = 0;
    HANDLE f = ini_oeffnen(GENERIC_READ);
    if (f != INVALID_HANDLE_VALUE) {
        if (GetFileSize(f, NULL) >= sizeof(ini_text) || !ReadFile(f, ini_text, sizeof(ini_text) - 1, &laenge, NULL)) laenge = 0;
        CloseHandle(f);
    }
    ini_text[laenge] = 0;
    return laenge;
}

static char *ini_wert(const char *name)
{
    char *p = ini_text;
    int l = strlen(name);
    while (*p) {
        while (*p == ' ' || *p == '\t') p++;
        if (!_strnicmp(p, name, l) && (!p[l] || strchr(" \t=\r\n", p[l]))) {
            for (p += l; *p && strchr(" \t=", *p); p++);
            return p;
        }
        while (*p && *p != '\n') p++;
        if (*p) p++;
    }
    return NULL;
}

static char *zahl_lesen(char *p, int *zahl)
{
    while (*p == ' ') p++;
    for (*zahl = 0; *p >= '0' && *p <= '9' && *zahl < 100000; p++) *zahl = *zahl * 10 + *p - '0';
    while (*p == ' ') p++;
    return p;
}

static char *groesse_lesen(char *p, int *b, int *h)
{
    if (!p) return NULL;
    p = zahl_lesen(p, b);
    if (!*b || (*p != 'x' && *p != 'X')) return NULL;
    p = zahl_lesen(p + 1, h);
    return *h ? p : NULL;
}

static void anzeigen_aufraeumen(void)
{
    char zeile[32], *wert, *rest;
    int b, h;
    DWORD laenge, n;
    HANDLE f;

    if (gr.kb == gr.gb || ist_blood_money() || !(laenge = ini_lesen())) return;
    wert = ini_wert("Resolution");
    rest = groesse_lesen(wert, &b, &h);
    if (!rest || b != gr.kb || h != gr.kh) return;
    f = ini_oeffnen(GENERIC_WRITE);
    if (f == INVALID_HANDLE_VALUE) return;
    wsprintfA(zeile, "%dx%d", gr.gb, gr.gh);
    WriteFile(f, ini_text, wert - ini_text, &n, NULL);
    WriteFile(f, zeile, strlen(zeile), &n, NULL);
    WriteFile(f, rest, laenge - (rest - ini_text), &n, NULL);
    SetEndOfFile(f);
    CloseHandle(f);
}

static int WINAPI start_GetSystemMetrics(int stelle)
{
    if (gr.kb != gr.gb && stelle == SM_CXSCREEN) return gr.kb;
    if (gr.kb != gr.gb && stelle == SM_CYSCREEN) return gr.kh;
    return GetSystemMetrics(stelle);
}

static Ersatz start_ersatz[] = {
    { "user32.dll", "GetSystemMetrics", start_GetSystemMetrics },
};

static struct { int gb, gh, kb, kh; } wahl;

static void wahl_rechnen(int b, int h)
{
    wahl.gb = wahl.kb = b;
    wahl.gh = wahl.kh = h;
    if (h <= ZEILEN_GENUG || MulDiv(b, ZEILEN_KLEIN, h) < 640) return;
    wahl.kb = MulDiv(b, ZEILEN_KLEIN, h);
    wahl.kh = ZEILEN_KLEIN;
}

static void wahl_gilt(void)
{
    gr.gb = wahl.gb;
    gr.gh = wahl.gh;
    gr.kb = wahl.kb;
    gr.kh = wahl.kh;
}

static void anzeigen_vorbereiten_hitman2(void)
{
    int b, h, ganz = GetSystemMetrics(SM_CYSCREEN);
    if (gr.kb) return;
    ini_lesen();
    if (!groesse_lesen(ini_wert("Resolution"), &b, &h)) return;
    if (h == ZEILEN_KLEIN && ganz > ZEILEN_GENUG) wahl_rechnen(MulDiv(b, ganz, h), ganz);
    else wahl_rechnen(b, h);
    wahl_gilt();
}

static void anzeigen_vorbereiten(void)
{
    static BOOL fertig;
    int b, h;

    if (GROESSER && ist_hitman2()) anzeigen_vorbereiten_hitman2();
    if (fertig || !GROESSER || !ist_contracts() || !steht_da(AUFLOESUNG_TEXT, "Resolution", 11)) return;
    fertig = TRUE;
    ini_lesen();
    if (ini_wert("Window")) return;
    if (!groesse_lesen(ini_wert("Resolution"), &b, &h) || h == ZEILEN_KLEIN) {
        b = GetSystemMetrics(SM_CXSCREEN);
        h = GetSystemMetrics(SM_CYSCREEN);
    }
    wahl_rechnen(b, h);
    originale_suchen(start_ersatz, ANZAHL(start_ersatz));
    if (wahl.kb != wahl.gb && !exe_schreiben((BYTE *)AUFLOESUNG_TEXT, "_", 1)) return;
    importe_tauschen(GetModuleHandleA(NULL), start_ersatz, ANZAHL(start_ersatz));
    wahl_gilt();
}

static void anzeigen_anlegen(int b, int h)
{
    if (gr.kb && b == wahl.kb && h == wahl.kh) wahl_gilt();
}

static void anzeigen_puffer(UINT *b, UINT *h)
{
    if (!gr.kb) return;
    if (steht_da(AUFLOESUNG_TEXT, "_esolution", 11)) exe_schreiben((BYTE *)AUFLOESUNG_TEXT, "R", 1);
    gr.an = gr.kb != gr.gb && *b == gr.kb && *h == gr.kh;
    if (!gr.an) return;
    *b = gr.gb;
    *h = gr.gh;
}

static void anzeigen_fenster(int *b, int *h)
{
    if (!gr.kb || z.breite != gr.kb || z.hoehe != gr.kh) return;
    *b = MulDiv(*b, gr.gh, gr.kh);
    *h = MulDiv(*h, gr.gh, gr.kh);
}

#define UMSTELLEN 0x41C3E0
#define WAEHLEN 0x6D1700
#define GEWAEHLT (*(BYTE **)0x79457C + 0x79)

typedef DWORD (__attribute__((fastcall)) *Umstellen_t)(BYTE *, DWORD);
typedef DWORD (__attribute__((fastcall)) *Waehlen_t)(void *, DWORD, const int *);
static void *alt_umstellen, *alt_waehlen;

static DWORD __attribute__((fastcall)) neu_umstellen(BYTE *sys, DWORD leer)
{
    int *w = (int *)(sys + 0x79);
    if (gr.an && w[0] == gr.kb && w[1] == gr.kh) wahl_rechnen(gr.gb, gr.gh);
    else wahl_rechnen(w[0], w[1]);
    w[0] = wahl.kb;
    w[1] = wahl.kh;
    return ((Umstellen_t)alt_umstellen)(sys, leer);
}

static DWORD __attribute__((fastcall)) neu_waehlen(void *wer, DWORD leer, const int *wunsch)
{
    DWORD ergebnis;
    int klein[4];
    memcpy(klein, wunsch, sizeof(klein));
    if (gr.an && wunsch[0] == gr.gb && wunsch[1] == gr.gh) {
        klein[0] = gr.kb;
        klein[1] = gr.kh;
    }
    ergebnis = ((Waehlen_t)alt_waehlen)(wer, leer, klein);
    memcpy(GEWAEHLT, wunsch, 8);
    return ergebnis;
}

static void anzeigen_bild(void)
{
    int *w;
    if (!gr.an || !alt_waehlen) return;
    w = (int *)GEWAEHLT;
    if (w[0] != gr.kb || w[1] != gr.kh) return;
    w[0] = gr.gb;
    w[1] = gr.gh;
}

static void anzeigen_einbauen(void)
{
    if (!gr.kb || alt_umstellen || !ist_contracts()) return;
    if (!steht_da(0x41C473, "\x8B\x46\x79\x8B\x4E\x7D\x8B\x96\x85\x00\x00\x00\x89\x46\x71", 15) || !steht_da(WAEHLEN, "\x8B\x15\x7C\x45\x79\x00", 6)) return;
    alt_umstellen = funktion_umlenken(UMSTELLEN, "\x55\x8B\xEC\x6A\xFF", 5, neu_umstellen);
    if (alt_umstellen) alt_waehlen = funktion_umlenken(WAEHLEN, "\x8B\x15\x7C\x45\x79\x00", 6, neu_waehlen);
}

#define UMRECHNEN (gr.an && z.aktiv && !gr.pause)

static int gross_x(int x) { return MulDiv(x, gr.gb, gr.kb); }
static int gross_y(int y) { return MulDiv(y, gr.gh, gr.kh); }

static void gross_rechteck(RECT *r, const RECT *klein)
{
    SetRect(r, gross_x(klein->left), gross_y(klein->top), gross_x(klein->right), gross_y(klein->bottom));
}

static BOOL ist_gross(const Beschreibung *d)
{
    return gr.an && z.aktiv && d->Width == gr.gb && d->Height == gr.gh && (d->Usage & (ZIEL | TIEFE));
}

static BOOL flaeche_gross(void *flaeche)
{
    Beschreibung d;
    return UMRECHNEN && flaeche && SUCCEEDED(((FlaecheLesen_t)METHODE(flaeche, FL_GetDesc))(flaeche, &d)) && ist_gross(&d);
}

static BOOL ziel_gross(void *dev)
{
    void *f = NULL;
    BOOL ja;
    if (!UMRECHNEN || FAILED(((ZielHolen_t)METHODE(dev, DEV_GetRenderTarget))(dev, 0, &f))) return FALSE;
    ja = flaeche_gross(f);
    loslassen(f);
    return ja;
}

static BOOL fragt_d3d8(const void *von)
{
    static BYTE *anfang, *ende;
    if (!anfang) {
        BYTE *m = (BYTE *)GetModuleHandleA(ist_blood_money() ? NULL : DAVOR);
        if (!m) return FALSE;
        ende = m + ((IMAGE_NT_HEADERS *)(m + ((IMAGE_DOS_HEADER *)m)->e_lfanew))->OptionalHeader.SizeOfImage;
        anfang = m;
    }
    return (BYTE *)von >= anfang && (BYTE *)von < ende;
}

static void klein_nennen(Beschreibung *d, const void *von)
{
    if (!ist_gross(d) || !fragt_d3d8(von)) return;
    d->Width = gr.kb;
    d->Height = gr.kh;
}

static HRESULT WINAPI neu_GetDesc(void *flaeche, Beschreibung *d)
{
    HRESULT hr = ((FlaecheLesen_t)original(flaeche, FL_GetDesc))(flaeche, d);
    if (SUCCEEDED(hr)) klein_nennen(d, __builtin_return_address(0));
    return hr;
}

static HRESULT WINAPI neu_GetLevelDesc(void *textur, UINT stufe, Beschreibung *d)
{
    HRESULT hr = ((GetLevelDesc_t)original(textur, TEX_GetLevelDesc))(textur, stufe, d);
    if (SUCCEEDED(hr)) klein_nennen(d, __builtin_return_address(0));
    return hr;
}

static void flaeche_umbiegen(void *flaeche)
{
    if (flaeche) methode_tauschen(flaeche, FL_GetDesc, neu_GetDesc, FALSE);
}

static BOOL textur_vergroessern(UINT *b, UINT *h, DWORD zweck)
{
    if (!UMRECHNEN || !(zweck & (ZIEL | TIEFE)) || *b != gr.kb || *h != gr.kh) return FALSE;
    *b = gr.gb;
    *h = gr.gh;
    return TRUE;
}

static void textur_umbiegen(void *textur)
{
    void *f = NULL;
    methode_tauschen(textur, TEX_GetLevelDesc, neu_GetLevelDesc, FALSE);
    if (SUCCEEDED(((ZielHolen_t)METHODE(textur, TEX_GetSurfaceLevel))(textur, 0, &f))) flaeche_umbiegen(f);
    loslassen(f);
}

static HRESULT flaeche_anlegen(int stelle, void *dev, UINT b, UINT h, DWORD format, DWORD ms, DWORD msq, BOOL angabe, void **f, HANDLE *geteilt)
{
    HRESULT hr;
    BOOL gross = textur_vergroessern(&b, &h, ZIEL);
    hr = ((FlaecheAnlegen_t)original(dev, stelle))(dev, b, h, format, ms, msq, angabe, f, geteilt);
    if (gross && SUCCEEDED(hr)) flaeche_umbiegen(*f);
    return hr;
}

static HRESULT WINAPI neu_CreateRenderTarget(void *dev, UINT b, UINT h, DWORD format, DWORD ms, DWORD msq, BOOL sperrbar, void **f, HANDLE *geteilt)
{
    return flaeche_anlegen(DEV_CreateRenderTarget, dev, b, h, format, ms, msq, sperrbar, f, geteilt);
}

static HRESULT WINAPI neu_CreateDepthStencilSurface(void *dev, UINT b, UINT h, DWORD format, DWORD ms, DWORD msq, BOOL wegwerfen, void **f, HANDLE *geteilt)
{
    return flaeche_anlegen(DEV_CreateDepthStencilSurface, dev, b, h, format, ms, msq, wegwerfen, f, geteilt);
}

static HRESULT WINAPI neu_SetViewport(void *dev, Sicht *s)
{
    Sicht g;
    if (s && s->X + s->Width <= gr.kb && s->Y + s->Height <= gr.kh && ziel_gross(dev)) {
        g = *s;
        g.X = gross_x(s->X);
        g.Y = gross_y(s->Y);
        g.Width = gross_x(s->X + s->Width) - g.X;
        g.Height = gross_y(s->Y + s->Height) - g.Y;
        s = &g;
    }
    return ((Ansicht_t)original(dev, DEV_SetViewport))(dev, s);
}

static HRESULT WINAPI neu_SetScissorRect(void *dev, const RECT *r)
{
    typedef HRESULT (WINAPI *Ausschnitt_t)(void *, const RECT *);
    RECT g;
    if (r && ziel_gross(dev)) { gross_rechteck(&g, r); r = &g; }
    return ((Ausschnitt_t)original(dev, DEV_SetScissorRect))(dev, r);
}

static HRESULT WINAPI neu_GetViewport(void *dev, Sicht *s)
{
    HRESULT hr = ((Ansicht_t)original(dev, DEV_GetViewport))(dev, s);
    if (SUCCEEDED(hr) && ziel_gross(dev)) {
        int r = MulDiv(s->X + s->Width, gr.kb, gr.gb), u = MulDiv(s->Y + s->Height, gr.kh, gr.gh);
        s->X = MulDiv(s->X, gr.kb, gr.gb);
        s->Y = MulDiv(s->Y, gr.kh, gr.gh);
        s->Width = r - s->X;
        s->Height = u - s->Y;
    }
    return hr;
}

static HRESULT WINAPI neu_Clear(void *dev, DWORD anzahl, const RECT *r, DWORD f, DWORD farbe, float tiefe, DWORD stencil)
{
    Leeren_t alt = (Leeren_t)original(dev, DEV_Clear);
    RECT g[32];
    HRESULT hr = S_OK;
    DWORD i, n;

    if (!anzahl || !r || !ziel_gross(dev)) return alt(dev, anzahl, r, f, farbe, tiefe, stencil);
    for (; anzahl && SUCCEEDED(hr); anzahl -= n, r += n) {
        n = anzahl < ANZAHL(g) ? anzahl : ANZAHL(g);
        for (i = 0; i < n; i++) gross_rechteck(&g[i], &r[i]);
        hr = alt(dev, n, g, f, farbe, tiefe, stencil);
    }
    return hr;
}

static HRESULT WINAPI neu_StretchRect(void *dev, void *von, const RECT *rv, void *nach, const RECT *rn, DWORD filter)
{
    RECT gv, gn;
    if (rv && flaeche_gross(von)) { gross_rechteck(&gv, rv); rv = &gv; }
    if (rn && flaeche_gross(nach)) { gross_rechteck(&gn, rn); rn = &gn; }
    if ((rv == &gv || rn == &gn) && rv && rn && !filter && (rv->right - rv->left != rn->right - rn->left || rv->bottom - rv->top != rn->bottom - rn->top))
        filter = LINEAR;
    return ((Strecken_t)original(dev, DEV_StretchRect))(dev, von, rv, nach, rn, filter);
}

static HRESULT WINAPI neu_UpdateSurface(void *dev, void *von, const RECT *rv, void *nach, const POINT *ort)
{
    Hochladen_t alt = (Hochladen_t)original(dev, DEV_UpdateSurface);
    Beschreibung d;
    RECT r, klein, g;
    void *f = NULL;
    HRESULT hr;

    if (!flaeche_gross(nach) || FAILED(((FlaecheLesen_t)METHODE(von, FL_GetDesc))(von, &d))) return alt(dev, von, rv, nach, ort);
    if (rv) r = *rv;
    else SetRect(&r, 0, 0, d.Width, d.Height);
    klein = r;
    OffsetRect(&klein, (ort ? ort->x : 0) - r.left, (ort ? ort->y : 0) - r.top);
    gross_rechteck(&g, &klein);
    hr = ((FlaecheAnlegen_t)original(dev, DEV_CreateRenderTarget))(dev, r.right - r.left, r.bottom - r.top, d.Format, 0, 0, FALSE, &f, NULL);
    if (SUCCEEDED(hr)) hr = alt(dev, von, &r, f, NULL);
    if (SUCCEEDED(hr)) hr = ((Strecken_t)original(dev, DEV_StretchRect))(dev, f, NULL, nach, &g, LINEAR);
    loslassen(f);
    return hr;
}

static void *kleine_kopie(void *flaeche)
{
    void *dev = NULL, *f, *weiter;
    Beschreibung d;
    int i;

    if (!flaeche_gross(flaeche) || FAILED(((FlaecheLesen_t)METHODE(flaeche, FL_GetDesc))(flaeche, &d))) return NULL;
    if (FAILED(((FlaecheHolen_t)METHODE(flaeche, 3 ))(flaeche, &dev))) return NULL;
    for (f = NULL, i = d.MultiSampleType ? 0 : 1; i < 2; i++) {
        weiter = NULL;
        if (SUCCEEDED(((FlaecheAnlegen_t)original(dev, DEV_CreateRenderTarget))(dev, i ? gr.kb : gr.gb, i ? gr.kh : gr.gh, d.Format, 0, 0, FALSE, &weiter, NULL)))
            ((Strecken_t)original(dev, DEV_StretchRect))(dev, f ? f : flaeche, NULL, weiter, NULL, i ? LINEAR : 0);
        loslassen(f);
        f = weiter;
    }
    loslassen(dev);
    return f;
}

static struct { DWORD fvf, stufen; void *form, *shader; } ecken[16];
static int ecken_anzahl;
static BOOL ecken_sperre;
static DWORD ecken_welche[4];
static void *ecken_geraet;
static ULONG ecken_halten;

static void ecken_vergessen(void)
{
    if (ecken_sperre || !ecken_anzahl) return;
    ecken_sperre = TRUE;
    while (ecken_anzahl) {
        ecken_anzahl--;
        loslassen(ecken[ecken_anzahl].form);
        loslassen(ecken[ecken_anzahl].shader);
    }
    ecken_halten = 0;
    ecken_sperre = FALSE;
}

static ULONG ohne_ecken(void *dev, ULONG anzahl)
{
    return !ecken_sperre && dev == ecken_geraet && anzahl > ecken_halten ? anzahl - ecken_halten : anzahl;
}

static ULONG WINAPI neu_AddRef(void *dev)
{
    return ohne_ecken(dev, ((Freigeben_t)original(dev, DEV_AddRef))(dev));
}

static ULONG WINAPI neu_Release(void *dev)
{
    ULONG n = ((Freigeben_t)original(dev, DEV_Release))(dev);
    if (ecken_sperre || !ecken_halten || dev != ecken_geraet || n > ecken_halten) return ohne_ecken(dev, n);
    ecken_vergessen();
    return 0;
}

static ULONG geraet_zaehlen(void *dev)
{
    ((Freigeben_t)original(dev, DEV_AddRef))(dev);
    return ((Freigeben_t)original(dev, DEV_Release))(dev);
}

#define EIN(n) (0x90E40000 | (n))
#define ZAHL(n) (0xA0E40000 | (200 + (n)))
#define FARBE(n) (0xD00F0000 | (n))
#define TEXTURORT(n) (0xE00F0000 | (n))
enum { VS_MOV = 1, VS_ADD = 2, VS_MUL = 5, VS_RCP = 6, VS_MAX = 11, VS_DCL = 31 };

static int ecken_code_drei(DWORD *code, const Element *e, int n)
{
    static const DWORD rechnen[] = {
        0x0300000B, 0x80080001, 0x90FF0000, 0xA0FF0000 | 201, 0x02000006, 0x80080001, 0x80FF0001,
        0x03000005, 0x800F0000, EIN(0), ZAHL(0), 0x03000002, 0x800F0000, 0x80E40000, ZAHL(1),
        0x03000005, 0x80070000, 0x80E40000, 0x80FF0001, 0x02000001, 0x80080000, 0x80FF0001, 0x02000001, 0xE00F0000, 0x80E40000
    };
    int i, c = 0;
    code[c++] = 0xFFFE0300;
    for (i = 0; i < n; i++) { code[c++] = 0x0200001F; code[c++] = 0x80000000 | e[i].zweck | e[i].nummer << 16; code[c++] = 0x900F0000 | i; }
    for (i = 0; i < n; i++) { code[c++] = 0x0200001F; code[c++] = 0x80000000 | e[i].zweck | e[i].nummer << 16; code[c++] = 0xE00F0000 | i; }
    memcpy(code + c, rechnen, sizeof(rechnen));
    c += ANZAHL(rechnen);
    for (i = 1; i < n; i++) { code[c++] = 0x02000001; code[c++] = 0xE00F0000 | i; code[c++] = EIN(i); }
    code[c++] = 0xFFFF;
    return c;
}

static BOOL shader_drei(void *dev)
{
    typedef HRESULT (WINAPI *Lesen_t)(void *, void *, UINT *);
    static DWORD code[16384];
    UINT laenge = sizeof(code);
    void *shader = NULL;
    if (!ist_blood_money() || FAILED(((FlaecheHolen_t)METHODE(dev, DEV_GetPixelShader))(dev, &shader)) || !shader) return FALSE;
    code[0] = 0;
    ((Lesen_t)METHODE(shader, 4 ))(shader, code, &laenge);
    loslassen(shader);
    return code[0] == 0xFFFF0300;
}

static int ecken_programm(void *dev, DWORD fvf, BOOL drei)
{
    static const BYTE laenge[4] = { 2, 3, 4, 1 };
    Element e[16];
    DWORD code[160], stufen = drei ? 0x10000 : 0;
    ULONG vorher;
    int i, k, n = 0, c = 0, ort = 16, farben = 0, texturen = fvf >> 8 & 15, farbe[2] = { -1, -1 }, textur[8];

    if (dev != ecken_geraet) ecken_vergessen();
    ecken_geraet = dev;
    for (i = 0; i < 4; i++) stufen |= (ecken_welche[i] & 15) << 4 * i;
    for (i = 0; i < ecken_anzahl; i++) if (ecken[i].fvf == fvf && ecken[i].stufen == stufen) return i;
    if (ecken_anzahl == ANZAHL(ecken)) ecken_vergessen();
    if (texturen > 8) return -1;

    memset(e, 0, sizeof(e));
    e[n++].art = 3;
    if (fvf & 0x20) ort += 4;
    for (i = 0; i < 2; i++) if (fvf & (0x40 << i)) {
        farbe[i] = n;
        e[n].ort = ort; e[n].art = 4; e[n].zweck = 10; e[n].nummer = i;
        n++;
        ort += 4;
    }
    for (i = 0; i < texturen; i++) {
        k = laenge[fvf >> (16 + 2 * i) & 3];
        textur[i] = n;
        e[n].ort = ort; e[n].art = k - 1; e[n].zweck = 5; e[n].nummer = i;
        n++;
        ort += 4 * k;
    }
    e[n].strom = 0xFF; e[n].art = 17;

    code[c++] = 0xFFFE0101;
    for (i = 0; i < n; i++) { code[c++] = VS_DCL; code[c++] = 0x80000000 | e[i].zweck | e[i].nummer << 16; code[c++] = 0x900F0000 | i; }
    code[c++] = VS_MAX; code[c++] = 0x80080001; code[c++] = 0x90FF0000; code[c++] = 0xA0FF0000 | 201;
    code[c++] = VS_RCP; code[c++] = 0x80080001; code[c++] = 0x80FF0001;
    code[c++] = VS_MUL; code[c++] = 0x800F0000; code[c++] = EIN(0); code[c++] = ZAHL(0);
    code[c++] = VS_ADD; code[c++] = 0x800F0000; code[c++] = 0x80E40000; code[c++] = ZAHL(1);
    code[c++] = VS_MUL; code[c++] = 0x80070000; code[c++] = 0x80E40000; code[c++] = 0x80FF0001;
    code[c++] = VS_MOV; code[c++] = 0x80080000; code[c++] = 0x80FF0001;
    code[c++] = VS_MOV; code[c++] = 0xC00F0000; code[c++] = 0x80E40000;
    code[c++] = VS_MOV; code[c++] = FARBE(0); code[c++] = farbe[0] < 0 ? ZAHL(2) : EIN(farbe[0]);
    code[c++] = VS_MOV; code[c++] = FARBE(1); code[c++] = farbe[1] < 0 ? ZAHL(3) : EIN(farbe[1]);
    code[c++] = VS_MOV; code[c++] = 0xC00F0001; code[c++] = farbe[1] < 0 ? 0xA0FF0000 | 202 : 0x90FF0000 | farbe[1];
    for (i = 0; i < 4; i++) {
        k = stufen >> 4 * i & 15;
        code[c++] = VS_MOV; code[c++] = TEXTURORT(i); code[c++] = k < texturen ? EIN(textur[k]) : ZAHL(3);
    }
    code[c++] = 0xFFFF;
    if (drei) ecken_code_drei(code, e, n);

    i = ecken_anzahl;
    ecken[i].form = ecken[i].shader = NULL;
    ecken_sperre = TRUE;
    vorher = geraet_zaehlen(dev);
    if (SUCCEEDED(((Bauen_t)METHODE(dev, DEV_CreateVertexDeclaration))(dev, e, &ecken[i].form))
        && FAILED(((Bauen_t)METHODE(dev, DEV_CreateVertexShader))(dev, code, &ecken[i].shader))) {
        loslassen(ecken[i].form);
        ecken[i].form = NULL;
    }
    ecken_halten += geraet_zaehlen(dev) - vorher;
    ecken_sperre = FALSE;
    if (!ecken[i].form) return -1;
    ecken[i].fvf = fvf;
    ecken[i].stufen = stufen;
    return ecken_anzahl++;
}

static float ecken_zahlen[4][4];

static void ecken_stufen(void *dev, BOOL zurueck)
{
    int i;
    for (i = 0; i < 4; i++) if (ecken_welche[i] != i) tss_setzen(dev, i, TSS_WELCHE, zurueck ? ecken_welche[i] : i);
}

static DWORD ecken_vorher(void *dev)
{
    void *eigener = NULL;
    float zahlen[4][4] = { { 0, 0, 0, 0 }, { 0, 0, 0, 1e-6f }, { 1, 1, 1, 1 }, { 0, 0, 0, 0 } };
    DWORD fvf = 0;
    Sicht s;
    float tief;
    BOOL drei;
    int i;

    if (!UMRECHNEN || FAILED(((Eins_t)METHODE(dev, DEV_GetFVF))(dev, &fvf)) || (fvf & 0x400E) != 4 || !ziel_gross(dev)) return 0;
    ((Eins_t)METHODE(dev, DEV_GetVertexShader))(dev, &eigener);
    loslassen(eigener);
    if (eigener || FAILED(((Ansicht_t)original(dev, DEV_GetViewport))(dev, &s)) || !s.Width || !s.Height) return 0;
    drei = shader_drei(dev);
    for (i = 0; i < 4; i++) ecken_welche[i] = drei ? i : tss_lesen(dev, i, TSS_WELCHE);
    i = ecken_programm(dev, fvf, drei);
    if (i < 0) return 0;
    ecken_stufen(dev, FALSE);
    zahlen[0][0] = 2.0f * gr.gb / gr.kb / s.Width;
    zahlen[1][0] = 2.0f * (0.5f * gr.gb / gr.kb - 0.5f - s.X) / s.Width - 1;
    zahlen[0][1] = -2.0f * gr.gh / gr.kh / s.Height;
    zahlen[1][1] = 1 - 2.0f * (0.5f * gr.gh / gr.kh - 0.5f - s.Y) / s.Height;
    tief = s.MaxZ - s.MinZ;
    zahlen[0][2] = tief > 0 ? 1 / tief : 1;
    zahlen[1][2] = tief > 0 ? -s.MinZ / tief : 0;
    if (ist_blood_money()) ((Zahlen_t)METHODE(dev, DEV_GetVertexShaderConstantF))(dev, 200, ecken_zahlen[0], 4);
    ((Zahlen_t)METHODE(dev, DEV_SetVertexShaderConstantF))(dev, 200, zahlen[0], 4);
    ((Eins_t)METHODE(dev, DEV_SetVertexDeclaration))(dev, ecken[i].form);
    ((Eins_t)METHODE(dev, DEV_SetVertexShader))(dev, ecken[i].shader);
    return fvf;
}

static void ecken_nachher(void *dev, DWORD fvf)
{
    if (!fvf) return;
    ecken_stufen(dev, TRUE);
    ((Eins_t)METHODE(dev, DEV_SetVertexShader))(dev, NULL);
    ((Eins_t)METHODE(dev, DEV_SetFVF))(dev, (void *)fvf);
    if (ist_blood_money()) ((Zahlen_t)METHODE(dev, DEV_SetVertexShaderConstantF))(dev, 200, ecken_zahlen[0], 4);
}

static void anzeigen_geraet(void *dev)
{
    void *f = NULL;
    if (!gr.an) return;
    if (SUCCEEDED(((ZielHolen_t)METHODE(dev, DEV_GetRenderTarget))(dev, 0, &f))) flaeche_umbiegen(f);
    loslassen(f);
    f = NULL;
    if (SUCCEEDED(((FlaecheHolen_t)METHODE(dev, DEV_GetDepthStencilSurface))(dev, &f))) flaeche_umbiegen(f);
    loslassen(f);
}
