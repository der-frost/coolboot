typedef struct { float m[4][4]; } Matrix;

typedef HRESULT (WINAPI *CreateTexture_t)(void *, UINT, UINT, UINT, DWORD, DWORD, DWORD, void **, HANDLE *);
typedef HRESULT (WINAPI *SetTransform_t)(void *, DWORD, const Matrix *);
typedef HRESULT (WINAPI *Lesen_t)(void *, DWORD, DWORD *);
typedef HRESULT (WINAPI *Setzen_t)(void *, DWORD, DWORD);
typedef HRESULT (WINAPI *StufeLesen_t)(void *, DWORD, DWORD, DWORD *);
typedef HRESULT (WINAPI *StufeSetzen_t)(void *, DWORD, DWORD, DWORD);
typedef HRESULT (WINAPI *GetTexture_t)(void *, DWORD, void **);
typedef HRESULT (WINAPI *DrawPrimitive_t)(void *, DWORD, UINT, UINT);
typedef HRESULT (WINAPI *DrawIndexedPrimitive_t)(void *, DWORD, INT, UINT, UINT, UINT, UINT);
typedef HRESULT (WINAPI *DrawPrimitiveUP_t)(void *, DWORD, UINT, const void *, UINT);
typedef HRESULT (WINAPI *DrawIndexedPrimitiveUP_t)(void *, DWORD, UINT, UINT, UINT, const void *, DWORD, const void *, UINT);
typedef ULONG (WINAPI *Freigeben_t)(void *);

enum { RS_ZWRITE = 14, RS_ALPHATEST = 15, RS_CULL = 22, RS_ZFUNC = 23, RS_ALPHAREF = 24, RS_ALPHAFUNC = 25, RS_ALPHABLEND = 27, RS_STENCIL = 52,
       RS_FARBEN = 168, RS_DEPTHBIAS = 195 };
enum { TSS_ALPHAOP = 4, TSS_ALPHAARG1 = 5, TSS_ALPHAARG2 = 6, TSS_MATRIX = 24 };
enum { VERGLEICH_LESSEQUAL = 4, VERGLEICH_GREATER = 5, VERGLEICH_ALWAYS = 8 };
enum { TS_PROJEKTION = 3, TS_TEXTUR0 = 16, TS_WELT = 256 };

static struct {
    void *geraet;
    double weit, hoch;
    float streckung;
    DWORD winkel;
    BOOL breit_drin;
    BOOL ebenen_drin;
    BOOL lod_drin;
    Matrix projektion, textur;
    BOOL welt_leer, welt_visier;
    const void *laufend;
} c = { NULL, 1, 1, 1 };

static struct {
    int gb, gh;
    int kb, kh;
    BOOL an;
    int pause;
} gr;

static BOOL textur_vergroessern(UINT *b, UINT *h, DWORD zweck);
static void textur_umbiegen(void *textur);
static DWORD ecken_vorher(void *dev);
static void ecken_nachher(void *dev, DWORD fvf);
#ifdef SPIEL_BLOODMONEY
static DWORD schrift_vorher(void *dev);
static void schrift_nachher(void *dev, DWORD stufen);
#endif
#ifdef SPIEL_CODENAME
static BOOL cn_schrift_vorher(void *dev, const void *daten, UINT schritt, UINT ab, int anzahl);
static void cn_schrift_nachher(void *dev, BOOL war);
#define CN_VORHER(daten, schritt, ab, anzahl) BOOL cn_war = cn_schrift_vorher(dev, daten, schritt, ab, anzahl);
#define CN_NACHHER cn_schrift_nachher(dev, cn_war);
#else
#define CN_VORHER(daten, schritt, ab, anzahl)
#define CN_NACHHER
#endif

static const Matrix einheit = { { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 }, { 0, 0, 0, 1 } } };

static double c_tan(double x)
{
    double r;
    __asm__("fldl %1\n\tfptan\n\tfstp %%st(0)\n\tfstpl %0" : "=m"(r) : "m"(x));
    return r;
}

static double c_atan(double x)
{
    double r;
    __asm__("fldl %1\n\tfld1\n\tfpatan\n\tfstpl %0" : "=m"(r) : "m"(x));
    return r;
}

static double c_wurzel(double x)
{
    double r;
    __asm__("fldl %1\n\tfsqrt\n\tfstpl %0" : "=m"(r) : "m"(x));
    return r;
}

static double c_runden(double x)
{
    double r;
    __asm__("fldl %1\n\tfrndint\n\tfstpl %0" : "=m"(r) : "m"(x));
    return r;
}

static BOOL nahe(double a, double b, double wie_nahe)
{
    return a - b <= wie_nahe && b - a <= wie_nahe;
}

static DWORD rs_lesen(void *dev, DWORD was)
{
    DWORD wert = 0;
    return SUCCEEDED(((Lesen_t)METHODE(dev, DEV_GetRenderState))(dev, was, &wert)) ? wert : 0;
}

static void rs_setzen(void *dev, DWORD was, DWORD wert)
{
    ((Setzen_t)METHODE(dev, DEV_SetRenderState))(dev, was, wert);
}

static DWORD tss_lesen(void *dev, DWORD stufe, DWORD was)
{
    DWORD wert = 0;
    return SUCCEEDED(((StufeLesen_t)METHODE(dev, DEV_GetTextureStageState))(dev, stufe, was, &wert)) ? wert : 0;
}

static void tss_setzen(void *dev, DWORD stufe, DWORD was, DWORD wert)
{
    ((StufeSetzen_t)METHODE(dev, DEV_SetTextureStageState))(dev, stufe, was, wert);
}

static void matrix_setzen(void *dev, DWORD was, const Matrix *m)
{
    ((SetTransform_t)original(dev, DEV_SetTransform))(dev, was, m);
}

static void *textur_holen(void *dev)
{
    void *t = NULL;
    return SUCCEEDED(((GetTexture_t)METHODE(dev, DEV_GetTexture))(dev, 0, &t)) ? t : NULL;
}

static const void *textur_jetzt(void *dev)
{
    void *t = textur_holen(dev);
    if (t) ((Freigeben_t)METHODE(t, 2))(t);
    return t;
}

static BOOL verschoben(const Matrix *m)
{
    int i, k;
    for (i = 0; i < 4; i++) for (k = 0; k < 4; k++) if ((i != 2 || k > 1) && m->m[i][k] != einheit.m[i][k]) return FALSE;
    return m->m[2][0] != 0 || m->m[2][1] != 0;
}

static BOOL boden_bremsen(void *dev, UINT ecken, UINT dreiecke)
{
    static BOOL gesehen;
    static double anfang, zuletzt, weg;
    double ort = c.textur.m[2][1], schritt, boden, ganz;
    DWORD wert = rs_lesen(dev, RS_DEPTHBIAS);
    float tiefe = *(float *)&wert;
    Matrix m = c.textur;

    if (ecken != 335 || dreiecke != 1177) return FALSE;
    if (!gesehen) anfang = zuletzt = ort;
    gesehen = TRUE;
    schritt = ort - zuletzt;
    weg += schritt - c_runden(schritt);
    zuletzt = ort;
    boden = anfang + weg * (nahe(tiefe * 1048575.0, -4, 0.01) || nahe(tiefe * 65535.0, -4, 0.01) || nahe(tiefe * 32767.0, -4, 0.01)
                            ? 143.6 / 215.9 : 67.0 / 52.4);
    ganz = c_runden(boden);
    if (ganz > boden) ganz -= 1;
    m.m[2][1] = boden - ganz;
    matrix_setzen(dev, TS_TEXTUR0, &m);
    return TRUE;
}

typedef struct { DWORD Format, Type, Usage, Pool, MultiSampleType, MultiSampleQuality; UINT Width, Height; } Beschreibung;
typedef struct { INT Pitch; BYTE *pBits; } Gesperrt;
typedef DWORD (WINAPI *GetType_t)(void *);
typedef HRESULT (WINAPI *GetLevelDesc_t)(void *, UINT, Beschreibung *);
typedef HRESULT (WINAPI *TexturSperren_t)(void *, UINT, Gesperrt *, const RECT *, DWORD);
typedef HRESULT (WINAPI *TexturFreigeben_t)(void *, UINT);
typedef HRESULT (WINAPI *GetPrivateData_t)(void *, const GUID *, void *, DWORD *);
typedef HRESULT (WINAPI *SetPrivateData_t)(void *, const GUID *, const void *, DWORD, DWORD);

#define DXT(n) (0x00545844u | (DWORD)('0' + (n)) << 24)

static int alpha_lesen(DWORD format, const BYTE *bild, int zeile, int x, int y)
{
    const BYTE *b;
    int n, a0, a1;

    switch (format) {
    case D3DFMT_A8R8G8B8: return bild[y * zeile + x * 4 + 3];
    case 25: return *(WORD *)(bild + y * zeile + x * 2) & 0x8000 ? 255 : 0;
    case 26: return (*(WORD *)(bild + y * zeile + x * 2) >> 12) * 17;
    case DXT(1):
        b = bild + y / 4 * zeile + x / 4 * 8;
        n = *(DWORD *)(b + 4) >> 2 * (y % 4 * 4 + x % 4) & 3;
        return *(WORD *)b <= *(WORD *)(b + 2) && n == 3 ? 0 : 255;
    case DXT(3):
        b = bild + y / 4 * zeile + x / 4 * 16;
        return (*(WORD *)(b + y % 4 * 2) >> 4 * (x % 4) & 15) * 17;
    case DXT(5):
        b = bild + y / 4 * zeile + x / 4 * 16;
        a0 = b[0]; a1 = b[1];
        n = 3 * (y % 4 * 4 + x % 4);
        n = *(WORD *)(b + 2 + n / 8) >> n % 8 & 7;
        if (n < 2) return n ? a1 : a0;
        if (a0 > a1) return ((8 - n) * a0 + (n - 1) * a1) / 7;
        return n == 6 ? 0 : n == 7 ? 255 : ((6 - n) * a0 + (n - 1) * a1) / 5;
    }
    return -1;
}

static BOOL sieht_aus_wie_zaun(void *t)
{
    static const BYTE zaun[4][8] = {
        { 179, 165, 165, 165, 165, 165, 205, 226 }, { 179, 84, 84, 84, 84, 130, 165, 168 },
        { 180, 85, 85, 85, 85, 130, 165, 167 }, { 179, 165, 165, 165, 165, 165, 205, 226 },
    };
    Beschreibung d;
    Gesperrt g = { 0, NULL };
    BOOL ja = TRUE;
    int i, x, y, fb, fh;

    if (((GetType_t)METHODE(t, 10))(t) != 3 || FAILED(((GetLevelDesc_t)METHODE(t, 17))(t, 0, &d))) return FALSE;
    if (!d.Pool || !d.Height || d.Width != 2 * d.Height || d.Width % 8 || d.Height % 4 || alpha_lesen(d.Format, (BYTE *)&d, 0, 0, 0) < 0) return FALSE;
    if (FAILED(((TexturSperren_t)METHODE(t, 19))(t, 0, &g, NULL, 0x10 ))) return FALSE;
    fb = d.Width / 8;
    fh = d.Height / 4;
    for (i = 0; ja && g.pBits && i < 32; i++) {
        int summe = 0;
        for (y = 0; y < fh; y++) for (x = 0; x < fb; x++) summe += alpha_lesen(d.Format, g.pBits, g.Pitch, i % 8 * fb + x, i / 8 * fh + y);
        summe = summe / (fb * fh) - zaun[i / 8][i % 8];
        ja = summe >= -24 && summe <= 24;
    }
    ((TexturFreigeben_t)METHODE(t, 20))(t, 0);
    return ja && g.pBits;
}

static BOOL ist_zaun(void *dev)
{
    static const GUID merker = { 0x6B1F3C52, 0x8D0E, 0x4E57, { 0x9A, 0x41, 0x2C, 0x77, 0xE0, 0x5B, 0x1D, 0x93 } };
    void *t = textur_holen(dev);
    BYTE zaun = 0;
    DWORD laenge = 1;

    if (!t) return FALSE;
    if (FAILED(((GetPrivateData_t)METHODE(t, 5))(t, &merker, &zaun, &laenge))) {
        zaun = sieht_aus_wie_zaun(t);
        ((SetPrivateData_t)METHODE(t, 4))(t, &merker, &zaun, 1, 0);
    }
    ((Freigeben_t)METHODE(t, 2))(t);
    return zaun;
}

enum { NICHTS, ZAUN, LAUFEND, LAUFEND_BODEN, VISIER };

static DWORD zaun_vorher[4];

static int zeichnen_vorher(void *dev, UINT ecken, UINT dreiecke)
{
    if (rs_lesen(dev, RS_CULL) > 1 && rs_lesen(dev, RS_ALPHABLEND) && ist_zaun(dev)) {
        zaun_vorher[0] = rs_lesen(dev, RS_ALPHATEST);
        zaun_vorher[1] = rs_lesen(dev, RS_ALPHAREF);
        zaun_vorher[2] = rs_lesen(dev, RS_ALPHAFUNC);
        zaun_vorher[3] = rs_lesen(dev, RS_CULL);
        if (!zaun_vorher[0]) {
            rs_setzen(dev, RS_ALPHAREF, 8);
            rs_setzen(dev, RS_ALPHAFUNC, VERGLEICH_GREATER);
            rs_setzen(dev, RS_ALPHATEST, 1);
        }
        rs_setzen(dev, RS_CULL, 1);
        return ZAUN;
    }
    if (c.laufend && c.laufend == textur_jetzt(dev) && !tss_lesen(dev, 0, TSS_MATRIX)) {
        tss_setzen(dev, 0, TSS_MATRIX, 2);
        return boden_bremsen(dev, ecken, dreiecke) ? LAUFEND_BODEN : LAUFEND;
    }
    if (c.welt_visier && rs_lesen(dev, RS_ZFUNC) == VERGLEICH_LESSEQUAL && !rs_lesen(dev, RS_ZWRITE)) {
        rs_setzen(dev, RS_ZFUNC, VERGLEICH_ALWAYS);
        return VISIER;
    }
    return NICHTS;
}

static void zeichnen_nachher(void *dev, int was)
{
    switch (was) {
    case ZAUN:
        rs_setzen(dev, RS_CULL, zaun_vorher[3]);
        rs_setzen(dev, RS_ALPHATEST, zaun_vorher[0]);
        rs_setzen(dev, RS_ALPHAFUNC, zaun_vorher[2]);
        rs_setzen(dev, RS_ALPHAREF, zaun_vorher[1]);
        break;
    case LAUFEND_BODEN:
        matrix_setzen(dev, TS_TEXTUR0, &c.textur);
    case LAUFEND:
        tss_setzen(dev, 0, TSS_MATRIX, 0);
        break;
    case VISIER:
        rs_setzen(dev, RS_ZFUNC, VERGLEICH_LESSEQUAL);
        break;
    }
}

static BOOL anzeige_vorher(void *dev)
{
    Matrix m;
    if (!c.breit_drin || !z.aktiv || !c.welt_leer || (c.weit == 1 && c.streckung == 1) || c.projektion.m[0][0] <= 0) return FALSE;
    if (rs_lesen(dev, RS_ZFUNC) != VERGLEICH_ALWAYS) return FALSE;
    if (!nahe(c.projektion.m[1][1] / c.projektion.m[0][0] * z.hoehe / z.breite, 1, 1e-3)) return FALSE;
    m = c.projektion;
    m.m[0][0] *= c.weit;
    m.m[1][1] *= c.hoch;
    matrix_setzen(dev, TS_PROJEKTION, &m);
    return TRUE;
}

static HRESULT WINAPI neu_SetTransform(void *dev, DWORD was, const Matrix *m)
{
    if (m && was == TS_PROJEKTION) c.projektion = *m;
    if (m && was == TS_WELT) {
        const float (*w)[4] = m->m;
        c.welt_leer = !memcmp(m, &einheit, sizeof(einheit));
        c.welt_visier = w[0][0] == 1 && w[0][1] == 0 && w[0][2] == 0 && w[1][0] == 0 && w[1][1] == 0 && w[1][2] == -1 && w[2][0] == 0
                     && w[2][1] == 1 && w[2][2] == 0 && w[3][0] == 0 && w[3][1] == 0 && w[3][2] > 0;
    }
    if (m && was == TS_TEXTUR0) {
        c.textur = *m;
        c.laufend = verschoben(m) ? textur_jetzt(dev) : NULL;
    }
    return ((SetTransform_t)original(dev, DEV_SetTransform))(dev, was, m);
}

static HRESULT WINAPI neu_DrawPrimitive(void *dev, DWORD art, UINT von, UINT anzahl)
{
    BOOL anzeige = anzeige_vorher(dev);
    DWORD fertige = ecken_vorher(dev), schrift = schrift_vorher(dev);
    CN_VORHER(NULL, 0, von, anzahl + 2)
    HRESULT hr = ((DrawPrimitive_t)original(dev, DEV_DrawPrimitive))(dev, art, von, anzahl);
    CN_NACHHER
    schrift_nachher(dev, schrift);
    ecken_nachher(dev, fertige);
    if (anzeige) matrix_setzen(dev, TS_PROJEKTION, &c.projektion);
    return hr;
}

static HRESULT WINAPI neu_DrawPrimitiveUP(void *dev, DWORD art, UINT anzahl, const void *daten, UINT schritt)
{
    BOOL anzeige = anzeige_vorher(dev);
    DWORD fertige = ecken_vorher(dev), schrift = schrift_vorher(dev);
    CN_VORHER(daten, schritt, 0, anzahl + 2)
    HRESULT hr = ((DrawPrimitiveUP_t)original(dev, DEV_DrawPrimitiveUP))(dev, art, anzahl, daten, schritt);
    CN_NACHHER
    schrift_nachher(dev, schrift);
    ecken_nachher(dev, fertige);
    if (anzeige) matrix_setzen(dev, TS_PROJEKTION, &c.projektion);
    return hr;
}

static HRESULT WINAPI neu_DrawIndexedPrimitive(void *dev, DWORD art, INT basis, UINT ab, UINT ecken, UINT von, UINT anzahl)
{
    BOOL anzeige = anzeige_vorher(dev);
    int was = ist_contracts() ? zeichnen_vorher(dev, ecken, anzahl) : NICHTS;
    DWORD fertige = ecken_vorher(dev), schrift = schrift_vorher(dev);
    CN_VORHER(NULL, 0, basis + ab, ecken)
    HRESULT hr = ((DrawIndexedPrimitive_t)original(dev, DEV_DrawIndexedPrimitive))(dev, art, basis, ab, ecken, von, anzahl);
    CN_NACHHER
    schrift_nachher(dev, schrift);
    ecken_nachher(dev, fertige);
    zeichnen_nachher(dev, was);
    if (anzeige) matrix_setzen(dev, TS_PROJEKTION, &c.projektion);
    return hr;
}

static HRESULT WINAPI neu_DrawIndexedPrimitiveUP(void *dev, DWORD art, UINT ab, UINT ecken, UINT anzahl, const void *stellen, DWORD format,
                                                 const void *daten, UINT schritt)
{
    BOOL anzeige = anzeige_vorher(dev);
    DWORD fertige = ecken_vorher(dev), schrift = schrift_vorher(dev);
    CN_VORHER(daten, schritt, ab, ecken)
    HRESULT hr = ((DrawIndexedPrimitiveUP_t)original(dev, DEV_DrawIndexedPrimitiveUP))(dev, art, ab, ecken, anzahl, stellen, format, daten, schritt);
    CN_NACHHER
    schrift_nachher(dev, schrift);
    ecken_nachher(dev, fertige);
    if (anzeige) matrix_setzen(dev, TS_PROJEKTION, &c.projektion);
    return hr;
}

static HRESULT WINAPI neu_CreateTexture(void *dev, UINT b, UINT h, UINT stufen, DWORD zweck, DWORD format, DWORD wohin, void **t, HANDLE *geteilt)
{
    HRESULT hr;
    BOOL gross;

    if (ist_contracts() && z.aktiv && stufen == 1 && (zweck & 1 ) && b == (UINT)z.breite / 2 && h == (UINT)z.hoehe / 2 && h > 240) {
        b = (z.breite * 240 + z.hoehe / 2) / z.hoehe;
        h = 240;
    }
    gross = textur_vergroessern(&b, &h, zweck);
    hr = ((CreateTexture_t)original(dev, DEV_CreateTexture))(dev, b, h, stufen, zweck, format, wohin, t, geteilt);
    if (gross && SUCCEEDED(hr)) textur_umbiegen(*t);
    return hr;
}

static void contracts_geraet(void *dev)
{
    c.geraet = dev;
    c.projektion = c.textur = einheit;
    c.welt_leer = TRUE;
    c.welt_visier = FALSE;
    c.laufend = NULL;
}

static BOOL steht_da(DWORD ort, const char *bytes, int laenge)
{
    BYTE *exe = (BYTE *)GetModuleHandleA(NULL);
    IMAGE_NT_HEADERS *kopf = (IMAGE_NT_HEADERS *)(exe + ((IMAGE_DOS_HEADER *)exe)->e_lfanew);
    return (DWORD)exe == 0x400000 && ort - 0x400000 + laenge <= kopf->OptionalHeader.SizeOfImage && !memcmp((void *)ort, bytes, laenge);
}

static BOOL umlenken(DWORD ort, const char *alt, int laenge, void *ziel, BYTE befehl)
{
    BYTE neu[16];
    DWORD weit = (DWORD)ziel - ort - 5;
    if (!steht_da(ort, alt, laenge)) return FALSE;
    memset(neu, 0x90, sizeof(neu));
    neu[0] = befehl;
    memcpy(neu + 1, &weit, 4);
    return exe_schreiben((BYTE *)ort, neu, laenge);
}

static void *funktion_umlenken(DWORD ort, const char *alt, int laenge, void *ziel)
{
    static BYTE *platz;
    static int belegt;
    BYTE *hier;
    DWORD weit;

    if (!steht_da(ort, alt, laenge)) return NULL;
    if (!platz) platz = (BYTE *)VirtualAlloc(NULL, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!platz) return NULL;
    hier = platz + belegt;
    memcpy(hier, alt, laenge);
    hier[laenge] = 0xE9;
    weit = ort + laenge - (DWORD)(hier + laenge + 5);
    memcpy(hier + laenge + 1, &weit, 4);
    if (!umlenken(ort, alt, laenge, ziel, 0xE9)) return NULL;
    belegt += 32;
    return hier;
}

typedef struct { DWORD edi, esi, ebp, esp, ebx, edx, ecx, eax; } Register;

#define ZWISCHENSTOPP(name, danach) \
    static void name(Register *r); \
    static void (*name##_c)(Register *) = name; \
    static DWORD name##_danach = danach; \
    static void name##_hier(void) { \
        __asm__("leave\n\tpusha\n\tmovl %%esp, %%ebp\n\tsubl $112, %%esp\n\tfnsave (%%esp)\n\tpushl %%ebp\n\tcall *%0\n\taddl $4, %%esp\n\t" \
                "frstor (%%esp)\n\tmovl %%ebp, %%esp\n\tpopa\n\tjmp *%1" : : "m"(name##_c), "m"(name##_danach)); \
    } \
    static void name(Register *r)

#define SPIELKAMERA 0x7207B0
#define LOD_WINKEL 0x73D920

static void lod_richten(void)
{
    double winkel = c_atan(c_tan(0.5881760120391846) * c.weit);
    if (c.lod_drin && memcmp((void *)LOD_WINKEL, &winkel, 8)) exe_schreiben((BYTE *)LOD_WINKEL, &winkel, 8);
}

static void contracts_bild_richten(void)
{
    int b = z.breite;
    if (!c.breit_drin || !z.aktiv) return;
    c.weit = 0.75 * b / z.hoehe;
    if (c.weit < 1) c.weit = 1;
    if (b / 3 >= z.hoehe) b /= 3;
    if (b / 2 >= z.hoehe) b /= 2;
    c.streckung = 4.0 / 3.0 * z.hoehe / b;
    c.hoch = c.weit * c.streckung;
    lod_richten();
}

static void ebenen_weiten(BYTE *ebenen, DWORD anzahl, DWORD hoechstens)
{
    float *p = (float *)ebenen;
    for (; anzahl && hoechstens; anzahl--, hoechstens--, p += 4) {
        double x = p[0] / c.weit, y = p[1] / c.hoch, l = c_wurzel(x * x + y * y + (double)p[2] * p[2]);
        if (l <= 0) continue;
        p[0] = x / l;
        p[1] = y / l;
        p[2] /= l;
        p[3] /= l;
    }
}

ZWISCHENSTOPP(winkel_holen, 0x623A8A)
{
    DWORD winkel = *(DWORD *)(r->edi + 0x58);
    if (*(DWORD *)r->edi == SPIELKAMERA) {
        float w = *(float *)&winkel;
        if (w > 0 && w < 3.14159f && c.weit != 1) {
            w = 2 * c_atan(c_tan(w / 2) * c.weit);
            winkel = *(DWORD *)&w;
        }
        c.winkel = winkel;
    }
    *(DWORD *)(r->esi + 0x104) = r->ecx = winkel;
}

ZWISCHENSTOPP(form_holen, 0x623B2E)
{
    if (*(DWORD *)r->edi == SPIELKAMERA) {
        *(float *)(r->esi + 0x124) *= c.streckung;
        if (!c.ebenen_drin) ebenen_weiten((BYTE *)r->esi + 0x30, *(DWORD *)(r->esi + 0x134) & 0x3FFFFFFF, (0x104 - 0x30) / 16);
    }
    *(DWORD *)(r->esi + 0xF0) = r->ecx = *(DWORD *)(r->edi + 0x6C);
}

typedef DWORD (__attribute__((fastcall)) *Ebenen_t)(BYTE *, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD);

static DWORD __attribute__((fastcall)) neu_ebenen(BYTE *kamera, DWORD leer, DWORD a1, DWORD a2, DWORD a3, DWORD a4, DWORD a5, DWORD a6)
{
    DWORD ergebnis = ((Ebenen_t)0x4378F0)(kamera, leer, a1, a2, a3, a4, a5, a6);
    ebenen_weiten(kamera + 0x74 + 0x38, *(DWORD *)(kamera + 0x74), 12);
    return ergebnis;
}

typedef void (__attribute__((fastcall)) *Ecke_t)(BYTE *, DWORD, float *, const float *);

static void __attribute__((fastcall)) neu_tuer(BYTE *angaben, DWORD leer, float *ecke, const float *punkt)
{
    DWORD winkel = *(DWORD *)(angaben + 0x104);
    ((Ecke_t)0x623F20)(angaben, leer, ecke, punkt);
    if (!winkel || winkel != c.winkel) return;
    if (c.weit > 1) ecke[0] *= c.weit;
    if (c.hoch > 1) ecke[1] *= c.hoch;
}

static void breitbild_einbauen(void)
{
    DWORD neu = (DWORD)neu_ebenen;

    if (!steht_da(0x623A81, "\x8B\x4F\x58\x89\x8E\x04\x01\x00\x00", 9)) return;
    if (!umlenken(0x623B25, "\x8B\x4F\x6C\x89\x8E\xF0\x00\x00\x00", 9, form_holen_hier, 0xE9)) return;
    umlenken(0x623A81, "\x8B\x4F\x58\x89\x8E\x04\x01\x00\x00", 9, winkel_holen_hier, 0xE9);
    c.breit_drin = TRUE;
    if (steht_da(0x720934, "\xF0\x78\x43\x00", 4) && exe_schreiben((BYTE *)0x720934, &neu, 4)) {
        c.ebenen_drin = TRUE;
        umlenken(0x6C234B, "\xE8\xD0\x1B\xF6\xFF", 5, neu_tuer, 0xE8);
        umlenken(0x6C23D0, "\xE8\x4B\x1B\xF6\xFF", 5, neu_tuer, 0xE8);
    }
    c.lod_drin = steht_da(LOD_WINKEL, "\x00\x00\x00\x80\x56\xD2\xE2\x3F", 8);
}

static DWORD regen_danach = 0x5D88C6;

static void regen_hier(void)
{
    __asm__("leave\n\tmovb 0x13b0(%%esi), %%al\n\tmovl 0x10(%%edi), %%ecx\n\ttestl %%ecx, %%ecx\n\tjz 1f\n\tcmpl $0, (%%ecx)\n\tjz 1f\n\t"
            "xorb %%al, %%al\n1:\tjmp *%0" : : "m"(regen_danach));
}

static const struct { int stufe; DWORD was, wert; } schatten_werte[] = {
    { 0, TSS_ALPHAOP, 2 }, { 0, TSS_ALPHAARG1, 2 }, { 1, TSS_ALPHAOP, 4 }, { 1, TSS_ALPHAARG1, 2 }, { 1, TSS_ALPHAARG2, 1 },
    { -1, RS_ALPHAREF, 0 }, { -1, RS_ALPHAFUNC, VERGLEICH_GREATER }, { -1, RS_ALPHATEST, 1 },
    { -1, 53, 1 }, { -1, 54, 1 }, { -1, 55, 3 },
    { -1, 56, 6 }, { -1, 57, 0 },
    { -1, 58, 0xFFFFFFFF }, { -1, 59, 0xFFFFFFFF }, { -1, RS_STENCIL, 1 },
};
static DWORD schatten_vorher[ANZAHL(schatten_werte)];
static BOOL schatten_an;

static void schatten_ende(void)
{
    int i;
    if (!schatten_an) return;
    schatten_an = FALSE;
    for (i = ANZAHL(schatten_werte) - 1; i >= 0; i--) {
        if (schatten_werte[i].stufe < 0) rs_setzen(c.geraet, schatten_werte[i].was, schatten_vorher[i]);
        else tss_setzen(c.geraet, schatten_werte[i].stufe, schatten_werte[i].was, schatten_vorher[i]);
    }
}

static void schatten_anfang(void)
{
    static DWORD marke = 1;
    int i;
    if (schatten_an || !c.geraet || rs_lesen(c.geraet, RS_STENCIL)) return;
    marke = marke == 255 ? 2 : marke + 1;
    for (i = 0; i < ANZAHL(schatten_werte); i++) {
        DWORD was = schatten_werte[i].was, wert = was == 57 ? marke : schatten_werte[i].wert;
        if (schatten_werte[i].stufe < 0) {
            schatten_vorher[i] = rs_lesen(c.geraet, was);
            rs_setzen(c.geraet, was, wert);
        }
        else {
            schatten_vorher[i] = tss_lesen(c.geraet, schatten_werte[i].stufe, was);
            tss_setzen(c.geraet, schatten_werte[i].stufe, was, wert);
        }
    }
    schatten_an = TRUE;
}

typedef DWORD (__attribute__((fastcall)) *Schatten_t)(void *, DWORD);
typedef DWORD (__attribute__((fastcall)) *SchattenZeichnen_t)(void *, DWORD, DWORD, DWORD);
static void *alt_schatten_malen, *alt_schatten_fertig, *alt_schatten_zeichnen;
static DWORD farben_vorher;

static DWORD __attribute__((fastcall)) neu_schatten_malen(void *wer, DWORD leer)
{
    DWORD ergebnis = ((Schatten_t)alt_schatten_malen)(wer, leer), farben = c.geraet ? rs_lesen(c.geraet, RS_FARBEN) : 0;
    farben_vorher = farben && farben != 15 ? farben : 0;
    if (farben_vorher) rs_setzen(c.geraet, RS_FARBEN, 15);
    return ergebnis;
}

static DWORD __attribute__((fastcall)) neu_schatten_fertig(void *wer, DWORD leer)
{
    DWORD ergebnis = ((Schatten_t)alt_schatten_fertig)(wer, leer);
    if (farben_vorher) rs_setzen(c.geraet, RS_FARBEN, farben_vorher);
    farben_vorher = 0;
    return ergebnis;
}

static DWORD __attribute__((fastcall)) neu_schatten_zeichnen(void *wer, DWORD leer, DWORD faengt_an, DWORD schatten)
{
    DWORD ergebnis;
    if (!(BYTE)faengt_an) schatten_ende();
    ergebnis = ((SchattenZeichnen_t)alt_schatten_zeichnen)(wer, leer, faengt_an, schatten);
    if ((BYTE)faengt_an) schatten_anfang();
    return ergebnis;
}

static void schatten_einbauen(void)
{
    if (!steht_da(0x5EB720, "\xA0\x7C\x23\x7A\x00", 5) || !steht_da(0x5EA2C0, "\x8A\x44\x24\x04\x81\xEC\xAC\x01\x00\x00", 10)) return;
    alt_schatten_fertig = funktion_umlenken(0x5EB780, "\xA0\x7C\x23\x7A\x00", 5, neu_schatten_fertig);
    if (!alt_schatten_fertig) return;
    alt_schatten_malen = funktion_umlenken(0x5EB720, "\xA0\x7C\x23\x7A\x00", 5, neu_schatten_malen);
    alt_schatten_zeichnen = funktion_umlenken(0x5EA2C0, "\x8A\x44\x24\x04\x81\xEC\xAC\x01\x00\x00", 10, neu_schatten_zeichnen);
}

static int uhr_schritte(BYTE *uhr, double schritte)
{
    static BYTE *wessen;
    static DWORD erwartet;
    static double rest;
    DWORD jetzt = *(DWORD *)(uhr + 0x28);
    int ganz;

    if (!(schritte >= 0 && schritte <= 1048576.0)) {
        wessen = NULL;
        return -1;
    }
    if (uhr != wessen || jetzt != erwartet) rest = 0;
    schritte += rest;
    ganz = (int)schritte;
    rest = schritte - ganz;
    wessen = uhr;
    erwartet = jetzt + ganz;
    return ganz;
}

static int (*uhr_schritte_c)(BYTE *, double) = uhr_schritte;
static DWORD uhr_original = 0x5FC8E0;

static void uhr_hier(void)
{
    __asm__("leave\n\tpushl %%ecx\n\tsubl $120, %%esp\n\tfnsave 12(%%esp)\n\tfldt 40(%%esp)\n\tfstpl 4(%%esp)\n\tmovl %%esi, (%%esp)\n\t"
            "call *%0\n\tfrstor 12(%%esp)\n\taddl $120, %%esp\n\tpopl %%ecx\n\tcmpl $-1, %%eax\n\tje 1f\n\t"
            "fstp %%st(0)\n\txorl %%edx, %%edx\n\tret\n1:\tjmp *%1" : : "m"(uhr_schritte_c), "m"(uhr_original));
}

static void uhr_einbauen(void)
{
    if (!steht_da(0x41E351, "\xD8\x8E\x51\x19\x00\x00\xD9\x05\x08\xE8\x70\x00\xD8\xC9\xE8\x7C\xE5\x1D\x00\x8B\x4E\x28\x03\xC8\x89\x4E\x28\xD9\x5E\x2C", 30)) return;
    if (!steht_da(0x5FC8E0, "\x55\x8B\xEC\x83\xC4\xF4\x9B\xD9\x7D\xFE\x9B\x66\x8B\x45\xFE\x80\xCC\x0C\x66\x89\x45\xFC", 22)) return;
    umlenken(0x41E35F, "\xE8\x7C\xE5\x1D\x00", 5, uhr_hier, 0xE8);
}

static void contracts_einbauen(void)
{
    static BOOL fertig;
    static const char rauch[] = "\x01\x01\xFE\xFF\x09\0\0\0\x00\x00\x01\xE0\x05\x00\xE4\xA0\x03\x00\xE4\x90\x09\0\0\0\x00\x00\x02\xE0\x06\x00\xE4\xA0\x03\x00\xE4\x90";
    static const char tropfen_a[] = "\xC7\x84\x24\xE0\x00\x00\x00\x00\x00\x00\xBF\x89\x9C\x24\xE4\x00\x00\x00\xC7\x84\x24\xE8\x00\x00\x00\x00\x00\x00\x3F"
                                    "\xC7\x84\x24\xEC\x00\x00\x00\x00\x00\x00\xBF";
    static const char tropfen_b[] = "\xC7\x84\x24\xB4\x01\x00\x00\x00\x00\x00\x00\xC7\x84\x24\xB8\x01\x00\x00\x00\x00\x80\x3F"
                                    "\xC7\x84\x24\xBC\x01\x00\x00\x00\x00\x00\x00";

    if (fertig || !ist_contracts()) return;
    fertig = TRUE;

    if (steht_da(0x77AC50, rauch, 36)) {
        exe_schreiben((BYTE *)0x77AC50 + 18, "\xF4", 1);
        exe_schreiben((BYTE *)0x77AC50 + 34, "\xF4", 1);
    }
    umlenken(0x5D88C0, "\x8A\x86\xB0\x13\x00\x00", 6, regen_hier, 0xE9);
    schatten_einbauen();
    if (steht_da(0x5EF760, "\x8A\x42\x6D\x84\xC0\x75", 6)) exe_schreiben((BYTE *)0x5EF763, "\x30", 1);
    if (steht_da(0x5D9BE9, tropfen_a, 40) && steht_da(0x5D9ECD, tropfen_b, 33)) {
        exe_schreiben((BYTE *)0x5D9BE9 + 10, "\x00", 1);
        exe_schreiben((BYTE *)0x5D9BE9 + 39, "\x00", 1);
        exe_schreiben((BYTE *)0x5D9ECD + 10, "\x3F", 1);
        exe_schreiben((BYTE *)0x5D9ECD + 32, "\x3F", 1);
    }
    if (BREITBILD) breitbild_einbauen();
    if (GEBREMST) uhr_einbauen();
}

static void contracts_form(int *b, int *h)
{
    if (!ist_contracts() || c.breit_drin) return;
    if (*b * 3 > *h * 4) *b = *h * 4 / 3;
    else *h = *b * 3 / 4;
}
