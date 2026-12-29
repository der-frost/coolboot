typedef HRESULT (WINAPI *FkEcken_t)(void *, DWORD, UINT, const void *, UINT);
typedef HRESULT (WINAPI *FkStellen_t)(void *, DWORD, INT, UINT, UINT, UINT, UINT);
typedef HRESULT (WINAPI *FkForm_t)(void *, DWORD *);
typedef HRESULT (WINAPI *FkQuelle_t)(void *, UINT, void **, UINT *, UINT *);
typedef HRESULT (WINAPI *FkSetzen_t)(void *, UINT, void *, UINT, UINT);
typedef HRESULT (WINAPI *FkSperren_t)(void *, UINT, UINT, void **, DWORD);
typedef HRESULT (WINAPI *FkOffen_t)(void *);
typedef ULONG (WINAPI *FkFrei_t)(void *);

enum { FK_LISTE = 4, FK_ECKEN = 24, FK_SCHRITT = 24, FK_FORM = 0x142 };
enum { FK_SetStreamSource = 100, FK_GetStreamSource = 101, FK_Release = 2, FK_Lock = 11, FK_Unlock = 12, FK_NUR_LESEN = 0x1010 };
static BOOL fk_nah(float a, float b) { return a - b < 0.02f && b - a < 0.02f; }

static float fk_mal(float wert, float f) { return (float)(int)(wert * f + 0.5f); }

static void fk_strecken(float *von, float *bis, float c, float f, int dick)
{
    float mitte = c - (dick - 1) / 2, lang;
    if (*von > c - 0.5f) {
        lang = fk_mal(*bis - *von, f);
        *von = *von < c + 0.5f ? mitte : mitte + dick + fk_mal(*von - c - 1.0f, f);
        *bis = *von + lang;
        return;
    }
    if (*bis > c + 0.5f) {
        *von = mitte - fk_mal(c - *von, f);
        *bis = mitte + dick;
        return;
    }
    lang = fk_mal(*bis - *von, f);
    *bis = mitte - fk_mal(c - *bis, f);
    *von = *bis - lang;
}

static BOOL fk_balken(BYTE *ecken, int n, UINT schritt, float f)
{
    float l = 1e9f, o = 1e9f, r = -1e9f, u = -1e9f, mx = (z.breite - 1) / 2.0f, my = (z.hoehe - 1) / 2.0f, neben, x, y, l2, o2, r2, u2;
    int i, dick = (int)(f + 0.5f);

    for (i = 0; i < n; i++) {
        float *e = (float *)(ecken + i * schritt);
        if (e[0] < l) l = e[0];
        if (e[0] > r) r = e[0];
        if (e[1] < o) o = e[1];
        if (e[1] > u) u = e[1];
    }
    if (l < 0 || o < 0 || r > z.breite || u > z.hoehe) return FALSE;
    if (fk_nah(u - o, 1.0f) && r - l > 0.5f && r - l < 300.0f) neben = o - my;
    else if (fk_nah(r - l, 1.0f) && u - o > 0.5f && u - o < 300.0f) neben = l - mx;
    else return FALSE;
    if (!fk_nah(neben, 0) && !fk_nah(neben, -0.5f) && !fk_nah(neben, 0.5f)) return FALSE;
    l2 = l; r2 = r; o2 = o; u2 = u;
    fk_strecken(&l2, &r2, mx + neben, f, dick);
    fk_strecken(&o2, &u2, my + neben, f, dick);
    x = (l + r) / 2;
    y = (o + u) / 2;
    for (i = 0; i < n; i++) {
        float *e = (float *)(ecken + i * schritt);
        e[0] = e[0] < x ? l2 : r2;
        e[1] = e[1] < y ? o2 : u2;
    }
    return TRUE;
}

static HRESULT WINAPI fk_DrawIndexedPrimitive(void *dev, DWORD art, INT basis, UINT ab, UINT ecken, UINT von, UINT anzahl)
{
    static const BYTE folge[6] = { 0, 1, 2, 0, 2, 3 };
    static BYTE kopie[FK_ECKEN * FK_SCHRITT], liste[FK_ECKEN / 4 * 6 * FK_SCHRITT];
    FkStellen_t alt = (FkStellen_t)original(dev, DEV_DrawIndexedPrimitive);
    void *puffer = NULL, *daten = NULL;
    UINT versatz = 0, schritt = 0, ort;
    DWORD form = 0;
    float f;
    int i, k, treffer = 0;
    HRESULT hr;

    if (art != FK_LISTE || ecken < 4 || ecken > FK_ECKEN || anzahl * 2 != ecken || !GROESSER || !z.aktiv) return alt(dev, art, basis, ab, ecken, von, anzahl);
    f = fu_faktor(FU_MARKER);
    if (f < 1.01f || FAILED(((FkForm_t)METHODE(dev, DEV_GetFVF))(dev, &form)) || form != FK_FORM) return alt(dev, art, basis, ab, ecken, von, anzahl);
    if (FAILED(((FkQuelle_t)METHODE(dev, FK_GetStreamSource))(dev, 0, &puffer, &versatz, &schritt)) || !puffer) return alt(dev, art, basis, ab, ecken, von, anzahl);
    ort = versatz + (basis + ab) * FK_SCHRITT;
    if (schritt == FK_SCHRITT && SUCCEEDED(((FkSperren_t)METHODE(puffer, FK_Lock))(puffer, ort, ecken * FK_SCHRITT, &daten, FK_NUR_LESEN))) {
        if (daten) memcpy(kopie, daten, ecken * FK_SCHRITT);
        ((FkOffen_t)METHODE(puffer, FK_Unlock))(puffer);
        for (i = 0; daten && i < (int)ecken; i += 4) treffer += fk_balken(kopie + i * FK_SCHRITT, 4, FK_SCHRITT, f);
    }
    if (treffer) {
        for (i = 0; i < (int)ecken / 4; i++) for (k = 0; k < 6; k++) memcpy(liste + (i * 6 + k) * FK_SCHRITT, kopie + (i * 4 + folge[k]) * FK_SCHRITT, FK_SCHRITT);
        hr = ((FkEcken_t)METHODE(dev, DEV_DrawPrimitiveUP))(dev, art, anzahl, liste, FK_SCHRITT);
        ((FkSetzen_t)METHODE(dev, FK_SetStreamSource))(dev, 0, puffer, versatz, schritt);
    }
    else hr = alt(dev, art, basis, ab, ecken, von, anzahl);
    ((FkFrei_t)METHODE(puffer, FK_Release))(puffer);
    return hr;
}