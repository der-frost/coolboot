typedef struct {
    DWORD nummer, seite;
    BYTE u0, v0, u1, v1, b, h;
    char x, y;
    char weiter, zeile;
    BYTE farbig, leer;
} Zeichen;

#define GS_VIELE 512
typedef struct { BYTE seite, u0, v0, u1, v1; } GsFeld;
static struct { DWORD schluessel; int anzahl, seiten; GsFeld feld[GS_VIELE]; } gs_arten[16];
static BYTE gs_bekannt;
static BYTE gs_alt[SCHRIFT_SEITE][SCHRIFT_SEITE], gs_belegt[SCHRIFT_SEITE][SCHRIFT_SEITE];

static void gs_lernen(BYTE *schrift)
{
    static struct { Zeichen *liste; int anzahl; DWORD seite; } gesehen[8];
    static int naechste;
    int *kopf = *(int **)(schrift + 0x8C), i, n, k;
    Zeichen *z = *(Zeichen **)(schrift + 0x90);
    DWORD h = 0x811C9DC5, erste = 0xFFFFFFFF;
    GsFeld *f;

    if (!kopf || !z || gs_bekannt == ANZAHL(gs_arten)) return;
    n = kopf[2];
    for (i = 0; i < ANZAHL(gesehen); i++) if (gesehen[i].liste == z && gesehen[i].anzahl == n && gesehen[i].seite == z->seite) return;
    if (n < 1 || n > GS_VIELE || IsBadReadPtr(z, n * sizeof(Zeichen))) return;
    i = naechste++ % ANZAHL(gesehen);
    gesehen[i].liste = z;
    gesehen[i].anzahl = n;
    gesehen[i].seite = z->seite;

    for (i = 0; i < n; i++) if (z[i].seite < erste) erste = z[i].seite;
    f = gs_arten[gs_bekannt].feld;
    gs_arten[gs_bekannt].seiten = 0;
    for (i = 0; i < n; i++, f++) {
        if (z[i].seite - erste > 63 || z[i].u1 > SCHRIFT_SEITE || z[i].v1 > SCHRIFT_SEITE) return;
        f->seite = (BYTE)(z[i].seite - erste);
        f->u0 = z[i].u0; f->v0 = z[i].v0; f->u1 = z[i].u1; f->v1 = z[i].v1;
        if (f->seite >= gs_arten[gs_bekannt].seiten) gs_arten[gs_bekannt].seiten = f->seite + 1;
        for (k = 0; k < sizeof(GsFeld); k++) h = (h ^ ((BYTE *)f)[k]) * 0x01000193;
    }
    for (i = 0; i < gs_bekannt; i++) if (gs_arten[i].schluessel == h && gs_arten[i].anzahl == n) return;
    gs_arten[gs_bekannt].schluessel = h;
    gs_arten[gs_bekannt].anzahl = n;
    gs_bekannt++;
}

static BOOL gs_passt(int art, int seite)
{
    const GsFeld *f = gs_arten[art].feld;
    int i, x, y, felder = 0;

    memset(gs_belegt, 0, sizeof(gs_belegt));
    for (i = 0; i < gs_arten[art].anzahl; i++, f++) {
        BOOL leer = TRUE;
        if (f->seite != seite || f->u1 <= f->u0 || f->v1 <= f->v0) continue;
        for (y = f->v0; y < f->v1; y++)
            for (x = f->u0; x < f->u1; x++) {
                gs_belegt[y][x] = 1;
                if (gs_alt[y][x]) leer = FALSE;
            }
        if (leer) return FALSE;
        felder++;
    }
    for (y = 0; y < SCHRIFT_SEITE; y++) for (x = 0; x < SCHRIFT_SEITE; x++) if (gs_alt[y][x] && !gs_belegt[y][x]) return FALSE;
    return felder > 0;
}

static BOOL gs_nachsehen(void *t, const Beschreibung *d, BOOL *nie)
{
    int x, y, art, seite;
    BOOL leer = TRUE;
    DWORD farbe, p;
    Gesperrt g;

    *nie = TRUE;
    if (schrift_bytes(d->Format) != 4 || FAILED(((TexturSperren_t)METHODE(t, TEX_LockRect))(t, 0, &g, NULL, 0x10 ))) return FALSE;
    if (g.pBits) {
        farbe = *(DWORD *)g.pBits & 0xFFFFFF;
        *nie = FALSE;
        for (y = 0; y < SCHRIFT_SEITE && !*nie; y++)
            for (x = 0; x < SCHRIFT_SEITE; x++) {
                p = ((DWORD *)(g.pBits + y * g.Pitch))[x];
                if ((p & 0xFFFFFF) != farbe) { *nie = TRUE; break; }
                gs_alt[y][x] = (BYTE)(p >> 24);
                if (gs_alt[y][x]) leer = FALSE;
            }
    }
    ((TexturFreigeben_t)METHODE(t, TEX_UnlockRect))(t, 0);
    if (*nie || leer) return FALSE;
    for (art = 0; art < gs_bekannt; art++)
        for (seite = 0; seite < gs_arten[art].seiten; seite++) if (gs_passt(art, seite)) return TRUE;
    return FALSE;
}

enum { GS_SCHRIFT = 0xFE, GS_NIE = 0xFF };

static BOOL gs_ist(void *t)
{
    Beschreibung d;
    DWORD laenge = 1;
    BYTE stand;
    BOOL nie;

    if (((GetType_t)METHODE(t, TEX_GetType))(t) != 3 || FAILED(((GetLevelDesc_t)METHODE(t, TEX_GetLevelDesc))(t, 0, &d))) return FALSE;
    if (d.Width != SCHRIFT_SEITE || d.Height != SCHRIFT_SEITE || !d.Pool) return FALSE;
    if (SUCCEEDED(((GetPrivateData_t)METHODE(t, TEX_GetPrivateData))(t, &glatt_merker, &stand, &laenge)) && (stand >= GS_SCHRIFT || stand == gs_bekannt))
        return stand == GS_SCHRIFT;
    methode_tauschen(t, TEX_UnlockRect, neu_UnlockRect, FALSE);
    stand = gs_nachsehen(t, &d, &nie) ? GS_SCHRIFT : nie ? GS_NIE : gs_bekannt;
    ((SetPrivateData_t)METHODE(t, TEX_SetPrivateData))(t, &glatt_merker, &stand, 1, 0);
    return stand == GS_SCHRIFT;
}

static DWORD gs_farbe_alt;

static DWORD __attribute__((fastcall)) gs_farbe(void *werk, DWORD leer, float *farbe, DWORD wert)
{
    const BYTE *von = __builtin_return_address(0);
    int i;
    if (gr.kb != gr.gb && (h2_passt(von, "8B 54 24 24 8A 86 9D 00 00 00") || h2_passt(von, "8B 4D 04 89 8E 8C 00 00 00 EB") || h2_passt(von, "8B 44 24 44 83 C6 28 83 C5 08")))
        for (i = -6; i <= -3; i++) farbe[i] += 1 / 16384.0f;
    return ((PadRuf2_t)gs_farbe_alt)(werk, leer, (DWORD)farbe, wert);
}

static BOOL gs_ueberall_tauschen(BYTE *f, void *unsere, int hoechstens)
{
    BYTE *p, *ende = NULL, *orte[8];
    DWORD neu = (DWORD)unsere;
    int i, n = 0;
    while (exe_stueck(&p, &ende))
        for (p = (BYTE *)(((DWORD)p + 3) & ~3u); p + 4 <= ende; p += 4)
            if (*(DWORD *)p == (DWORD)f) {
                if (n == hoechstens) return FALSE;
                orte[n++] = p;
            }
    for (i = 0; i < n; i++) exe_schreiben(orte[i], &neu, 4);
    return n > 0;
}

static void gs_einbauen(void)
{
    BYTE *f = h2_suchen("8B 44 24 08 8B 08 8B 54 24 04 89 0A C2 08 00 CC 56 8B 74 24 0C D9 46 0C");
    if (!f || gs_farbe_alt) return;
    gs_farbe_alt = (DWORD)f;
    gs_ueberall_tauschen(f, gs_farbe, 4);
}

typedef HRESULT (WINAPI *Filter_t)(void *, DWORD, DWORD, DWORD *);
typedef HRESULT (WINAPI *FilterSetzen_t)(void *, DWORD, DWORD, DWORD);
enum { DEV_GetSamplerState = 68, DEV_SetSamplerState = 69, SAMP_MAGFILTER = 5, FILTER_PUNKT = 1, RS_ANTIALIAS = 161 };

static void *gs_seite[8];
static DWORD gs_filter[8];
static int gs_eingesetzt;
static BOOL gs_antialias;

static void gs_merken(DWORD stufe, void *t)
{
    if (stufe >= ANZAHL(gs_seite)) return;
    if (t && (!gs_bekannt || !UMRECHNEN || !gs_ist(t))) t = NULL;
    gs_eingesetzt += (t != NULL) - (gs_seite[stufe] != NULL);
    gs_seite[stufe] = t;
}

static DWORD schrift_vorher(void *dev)
{
    DWORD i, stufen = 0;
    void *t;
    if (!gs_eingesetzt || !UMRECHNEN) return 0;
    for (i = 0; i < ANZAHL(gs_seite); i++) {
        if (!gs_seite[i]) continue;
        t = NULL;
        ((GetTexture_t)METHODE(dev, DEV_GetTexture))(dev, i, &t);
        loslassen(t);
        if (t != gs_seite[i]) continue;
        if (FAILED(((Filter_t)METHODE(dev, DEV_GetSamplerState))(dev, i, SAMP_MAGFILTER, &gs_filter[i])) || gs_filter[i] <= FILTER_PUNKT) continue;
        ((FilterSetzen_t)METHODE(dev, DEV_SetSamplerState))(dev, i, SAMP_MAGFILTER, FILTER_PUNKT);
        stufen |= 1 << i;
    }
    gs_antialias = stufen && rs_lesen(dev, RS_ANTIALIAS);
    if (gs_antialias) rs_setzen(dev, RS_ANTIALIAS, FALSE);
    return stufen;
}

static void schrift_nachher(void *dev, DWORD stufen)
{
    int i;
    if (stufen && gs_antialias) rs_setzen(dev, RS_ANTIALIAS, TRUE);
    for (i = 0; stufen; i++, stufen >>= 1) if (stufen & 1) ((FilterSetzen_t)METHODE(dev, DEV_SetSamplerState))(dev, i, SAMP_MAGFILTER, gs_filter[i]);
}
