#define KNOPFBILDER 0

#include "knoepfe.h"

enum { KN_A, KN_B, KN_X, KN_Y, KN_LB, KN_RB, KN_LT, KN_RT, KN_START, KN_BACK, KN_LS, KN_RS, KN_HOCH, KN_RUNTER, KN_LINKS, KN_RECHTS, KN_ALLE };

static struct {
    DWORD zeichen;
    BOOL da;
    Zeichen eigene[3][KN_ALLE];
} bb;

static const struct { int groesse, seiten, gross, seite, platz; } bb_schriften[] = { { 14, 2, 11, 8, 1 }, { 16, 2, 12, 6, 1 }, { 20, 5, 15, -3, 0 } };
static const struct { DWORD schluessel; int ab, groesse; } bb_plaetze[] = { { 0xE8A85800, 48, 21 }, { 0x238C062F, 56, 16 } };
static const DWORD bb_seiten[] = { 0x42CBF6F7, 0x523D30E2, 0xA35E7BC5, 0x857B5AC3, 0xD94014D9, 0x33A16E84, 0x84D4CB4C };

static void bb_ort(int platz, int bild, int *o)
{
    static const BYTE folge[KN_ALLE] = { KN_A, KN_B, KN_X, KN_Y, KN_LS, KN_LT, KN_RS, KN_HOCH, KN_RUNTER, KN_LINKS, KN_RECHTS, KN_RT, KN_LB, KN_RB, KN_START, KN_BACK };
    int i, g = bb_plaetze[platz].groesse;
    o[0] = 0;
    o[1] = bb_plaetze[platz].ab;
    for (i = 0; ; i++) {
        if (i == 6 || i == 12) {
            o[0] = 0;
            o[1] += g + 1;
        }
        o[2] = (knopf_masse[folge[i]][0] * g + 20) / 40;
        o[3] = (knopf_masse[folge[i]][1] * g + 20) / 40;
        if (folge[i] == bild) return;
        o[0] += o[2] + 1;
    }
}

static DWORD __attribute__((fastcall)) bb_zeichen(BYTE *schrift, DWORD leer, DWORD nummer)
{
    int *kopf = *(int **)(schrift + 0x8C);
    int i, n = nummer & 0xF, o[4];
    Zeichen *z0 = *(Zeichen **)(schrift + 0x90), *neu;

    if (GROESSER) gs_lernen(schrift);
    if (KNOPFBILDER && (nummer & ~0x8Fu) == 0x10 && kopf && z0)
        for (i = 0; i < ANZAHL(bb_schriften); i++) {
            if (kopf[0] != bb_schriften[i].groesse || kopf[5] != bb_schriften[i].seiten || z0->nummer != ' ') continue;
            neu = &bb.eigene[i][n];
            bb_ort(bb_schriften[i].platz, n, o);
            neu->nummer = nummer;
            neu->seite = z0->seite + bb_schriften[i].seite;
            neu->u0 = o[0]; neu->v0 = o[1]; neu->u1 = o[0] + o[2]; neu->v1 = o[1] + o[3];
            neu->b = o[2]; neu->h = o[3];
            neu->x = 1;
            neu->y = -(bb_schriften[i].gross + o[3]) / 2;
            neu->weiter = o[2] + 2;
            neu->zeile = kopf[3];
            neu->farbig = 1;
            return (DWORD)neu;
        }
    return ((PadRuf1_t)bb.zeichen)(schrift, leer, nummer);
}

static DWORD bb_punkt(const BYTE *punkte, int bild, const int *o, int x, int y)
{
    DWORD summe[4] = { 0, 0, 0, 0 }, p, a;
    int i, k, breit = knopf_masse[bild][0], hoch = knopf_masse[bild][1];

    for (i = 0; i < 36; i++) {
        int u = 4 * x + 2 * (i % 6) - 3 - 12 * o[0], v = 4 * y + 2 * (i / 6) - 3 - 12 * o[1];
        if (u < 0 || v < 0 || u >= 12 * o[2] || v >= 12 * o[3]) continue;
        u = u * breit / (12 * o[2]);
        v = v * hoch / (12 * o[3]);
        p = knopf_farben[punkte[v * breit + u]];
        a = p >> 24;
        summe[3] += a;
        for (k = 0; k < 3; k++) summe[k] += (p >> 8 * k & 255) * a;
    }
    if (!summe[3]) return 0x00303030;
    a = summe[3];
    p = (a + 18) / 36 << 24;
    for (k = 0; k < 3; k++) p |= (summe[k] + a / 2) / a << 8 * k;
    return p;
}

static void bb_malen(const Gesperrt *alt, const Gesperrt *neu, int platz)
{
    const BYTE *punkte = knopf_punkte;
    int x, y, k, i, o[4];

    for (y = 0; y < 3 * SCHRIFT_SEITE; y++)
        for (x = 0; x < 3 * SCHRIFT_SEITE; x++) {
            int l = (x + 2) / 3 - 1, r = l + 1, ob = (y + 2) / 3 - 1, un = ob + 1, fx = (x + 2) % 3, fy = (y + 2) % 3;
            const BYTE *a, *b;
            BYTE *ziel = neu->pBits + y * neu->Pitch + x * 4;
            if (l < 0) l = 0;
            if (ob < 0) ob = 0;
            if (r >= SCHRIFT_SEITE) r = SCHRIFT_SEITE - 1;
            if (un >= SCHRIFT_SEITE) un = SCHRIFT_SEITE - 1;
            a = alt->pBits + ob * alt->Pitch;
            b = alt->pBits + un * alt->Pitch;
            for (k = 0; k < 4; k++) {
                int oben = a[l * 4 + k] * (3 - fx) + a[r * 4 + k] * fx, unten = b[l * 4 + k] * (3 - fx) + b[r * 4 + k] * fx;
                ziel[k] = (oben * (3 - fy) + unten * fy + 4) / 9;
            }
        }
    for (i = 0; i < KN_ALLE; i++) {
        bb_ort(platz, i, o);
        for (y = 3 * o[1] - 1; y <= 3 * (o[1] + o[3]); y++)
            for (x = 3 * o[0] - 1; x <= 3 * (o[0] + o[2]); x++)
                if (x >= 0) ((DWORD *)(neu->pBits + y * neu->Pitch))[x] = bb_punkt(punkte, i, o, x, y);
        punkte += knopf_masse[i][0] * knopf_masse[i][1];
    }
}

static void *bb_anlegen(void *dev, void *t, const Beschreibung *d)
{
    DWORD schluessel;
    int i;
    void *neu = NULL;
    Gesperrt von, nach;

    if (schrift_bytes(d->Format) != 4 || !schrift_schluessel(t, d, &schluessel)) return NULL;
    for (i = 0; i < ANZAHL(bb_seiten); i++) if (bb_seiten[i] == schluessel) bb.da = TRUE;
    for (i = 0; i < ANZAHL(bb_plaetze) && bb_plaetze[i].schluessel != schluessel; i++);
    if (i == ANZAHL(bb_plaetze)) return NULL;
    if (FAILED(((CreateTexture_t)METHODE(dev, DEV_CreateTexture))(dev, 3 * SCHRIFT_SEITE, 3 * SCHRIFT_SEITE, 1, 0, D3DFMT_A8R8G8B8, 1 , &neu, NULL))) return NULL;
    if (SUCCEEDED(((TexturSperren_t)METHODE(t, TEX_LockRect))(t, 0, &von, NULL, 0x10 ))) {
        if (SUCCEEDED(((TexturSperren_t)METHODE(neu, TEX_LockRect))(neu, 0, &nach, NULL, 0))) {
            bb_malen(&von, &nach, i);
            ((TexturFreigeben_t)METHODE(neu, TEX_UnlockRect))(neu, 0);
            bb.da = TRUE;
        }
        ((TexturFreigeben_t)METHODE(t, TEX_UnlockRect))(t, 0);
    }
    return neu;
}

static void *bb_holen(void *dev, void *t)
{
    Beschreibung d;
    DWORD laenge = sizeof(void *);
    void *unsere = NULL;

    if (((GetType_t)METHODE(t, TEX_GetType))(t) != 3 || FAILED(((GetLevelDesc_t)METHODE(t, TEX_GetLevelDesc))(t, 0, &d))) return NULL;
    if (d.Width != SCHRIFT_SEITE || d.Height != SCHRIFT_SEITE || !d.Pool) return NULL;
    if (SUCCEEDED(((GetPrivateData_t)METHODE(t, TEX_GetPrivateData))(t, &schrift_merker, &unsere, &laenge))) return laenge == sizeof(void *) ? unsere : NULL;
    methode_tauschen(t, TEX_UnlockRect, neu_UnlockRect, FALSE);
    unsere = bb_anlegen(dev, t, &d);
    if (unsere) ((SetPrivateData_t)METHODE(t, TEX_SetPrivateData))(t, &schrift_merker, unsere, sizeof(void *), 1 );
    else ((SetPrivateData_t)METHODE(t, TEX_SetPrivateData))(t, &schrift_merker, &d, 1, 0);
    return unsere;
}

static HRESULT WINAPI blood_SetTexture(void *dev, DWORD stufe, void *t)
{
    void *unsere = t && bb.zeichen && KNOPFBILDER ? bb_holen(dev, t) : NULL;
    HRESULT hr;
    gs_merken(stufe, unsere ? NULL : t);
    hr = ((SetTexture_t)original(dev, DEV_SetTexture))(dev, stufe, unsere ? unsere : t);
    loslassen(unsere);
    return hr;
}

static void bb_einbauen(void)
{
    BYTE *f = h2_suchen("56 57 8B 3D ? ? ? ? 8B F1 8B 86 8C 00 00 00 8B 48 08 8B 96 90 00 00 00 68 ? ? ? ? 6A 14 51 52 8D 44 24 1C 50 FF D7");
    if (!f || bb.zeichen) return;
    bb.zeichen = (DWORD)f;
    if (!gs_ueberall_tauschen(f, bb_zeichen, 4)) bb.zeichen = 0;
}
