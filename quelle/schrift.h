#define SCHRIFT_SEITE 128
#define SCHRIFT_MAL 4
#define SCHRIFT_KENNUNG "COLDBOOT_SCHRIFT_1"

typedef HRESULT (WINAPI *SetTexture_t)(void *, DWORD, void *);
typedef HRESULT (WINAPI *FreePrivateData_t)(void *, const GUID *);
enum { TEX_SetPrivateData = 4, TEX_GetPrivateData = 5, TEX_FreePrivateData = 6, TEX_GetType = 10, TEX_LockRect = 19, TEX_UnlockRect = 20 };

static const GUID schrift_merker = { 0x6B1D7E52, 0x0C3F, 0x4A19, { 0x9D, 0x2E, 0x51, 0x7A, 0x33, 0xC8, 0x04, 0xE6 } };
static const GUID glatt_merker = { 0x2E90C4A7, 0x71B6, 0x4D0E, { 0x86, 0x5B, 0x1F, 0xD3, 0x7C, 0x08, 0xA2, 0x64 } };
static BYTE *schrift_daten;
static int schrift_laenge;

static void schrift_laden(void)
{
    static WCHAR pfad[MAX_PATH];
    BYTE *alles;
    DWORD groesse, n = 0;
    int ende, l;
    HANDLE f;

    if (schrift_daten) return;
    schrift_daten = (BYTE *)&schrift_laenge;
    if (!GetModuleFileNameW(eigene_dll, pfad, MAX_PATH)) return;
    f = CreateFileW(pfad, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return;
    groesse = GetFileSize(f, NULL);
    alles = groesse < 0x4000000 ? (BYTE *)VirtualAlloc(NULL, groesse, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE) : NULL;
    if (alles) ReadFile(f, alles, groesse, &n, NULL);
    CloseHandle(f);
    if (!alles) return;
    l = sizeof(SCHRIFT_KENNUNG) - 1;
    ende = (int)groesse - 23;
    if (n == groesse && ende > 0 && *(DWORD *)(alles + ende) <= 4096) {
        ende -= *(int *)(alles + ende) + l;
        if (ende > 8 && !memcmp(alles + ende, SCHRIFT_KENNUNG, l)) {
            l = *(int *)(alles + ende - 4);
            if (l > 4 && l <= ende - 4) {
                schrift_daten = alles + ende - 4 - l;
                schrift_laenge = l;
                return;
            }
        }
    }
    VirtualFree(alles, 0, MEM_RELEASE);
}

static int schrift_bytes(DWORD format)
{
    return format == D3DFMT_A8R8G8B8 ? 4 : format == 26 ? 2 : format == 28 ? 1 : 0;
}

static BOOL schrift_schluessel(void *t, const Beschreibung *d, DWORD *schluessel)
{
    DWORD h = 0x811C9DC5;
    int x, y, bytes = schrift_bytes(d->Format);
    Gesperrt g;

    if (!bytes || FAILED(((TexturSperren_t)METHODE(t, TEX_LockRect))(t, 0, &g, NULL, 0x10 ))) return FALSE;
    for (y = 0; g.pBits && y < SCHRIFT_SEITE; y++)
        for (x = 0; x < SCHRIFT_SEITE; x++) h = (h ^ (g.pBits[y * g.Pitch + (x + 1) * bytes - 1] >> 4)) * 0x01000193;
    ((TexturFreigeben_t)METHODE(t, TEX_UnlockRect))(t, 0);
    *schluessel = h;
    return g.pBits != NULL;
}

static BOOL schrift_auspacken(const BYTE *von, const BYTE *ende, BYTE *nach, int platz)
{
    while (platz) {
        int n;
        if (von >= ende) return FALSE;
        n = *von++;
        if (n < 128) {
            if (++n > platz || n > ende - von) return FALSE;
            memcpy(nach, von, n);
            von += n;
        } else {
            n = 257 - n;
            if (n > platz || von >= ende) return FALSE;
            memset(nach, *von++, n);
        }
        nach += n;
        platz -= n;
    }
    return TRUE;
}

static void *schrift_anlegen(void *dev, DWORD schluessel, DWORD format)
{
    const int seite = SCHRIFT_SEITE * SCHRIFT_MAL, durch = gr.gh <= 2 * gr.kh ? 2 : 1, b = seite / durch;
    BYTE *p = schrift_daten + 4, *ende = schrift_daten + schrift_laenge, *a;
    DWORD farbe;
    void *t = NULL;
    Gesperrt g;
    int x, y;

    while (ende - p >= 12 && ((DWORD *)p)[0] != schluessel) {
        if (((DWORD *)p)[2] > ende - p - 12) return NULL;
        p += 12 + ((DWORD *)p)[2];
    }
    if (ende - p < 12 || ((DWORD *)p)[2] > ende - p - 12) return NULL;
    farbe = format == 28 ? 0 : ((DWORD *)p)[1] & 0xFFFFFF;
    a = (BYTE *)VirtualAlloc(NULL, seite * seite, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!a) return NULL;
    if (schrift_auspacken(p + 12, p + 12 + ((DWORD *)p)[2], a, seite * seite)
        && SUCCEEDED(((CreateTexture_t)original(dev, DEV_CreateTexture))(dev, b, b, 1, 0, D3DFMT_A8R8G8B8, 1 , &t, NULL))) {
        if (SUCCEEDED(((TexturSperren_t)METHODE(t, TEX_LockRect))(t, 0, &g, NULL, 0))) {
            for (y = 0; y < b; y++)
                for (x = 0; x < b; x++) {
                    BYTE *q = a + (y * seite + x) * durch;
                    DWORD deckt = durch == 1 ? *q : (q[0] + q[1] + q[seite] + q[seite + 1] + 2) / 4;
                    ((DWORD *)(g.pBits + y * g.Pitch))[x] = deckt << 24 | farbe;
                }
            ((TexturFreigeben_t)METHODE(t, TEX_UnlockRect))(t, 0);
        } else {
            loslassen(t);
            t = NULL;
        }
    }
    VirtualFree(a, 0, MEM_RELEASE);
    return t;
}

static HRESULT WINAPI neu_UnlockRect(void *t, UINT stufe)
{
    if (!stufe) {
        ((FreePrivateData_t)METHODE(t, TEX_FreePrivateData))(t, &schrift_merker);
        ((FreePrivateData_t)METHODE(t, TEX_FreePrivateData))(t, &glatt_merker);
    }
    return ((TexturFreigeben_t)original(t, TEX_UnlockRect))(t, stufe);
}

static void *schrift_holen(void *dev, void *t)
{
    Beschreibung d;
    DWORD laenge = sizeof(void *), schluessel;
    void *scharf = NULL;

    if (((GetType_t)METHODE(t, TEX_GetType))(t) != 3 || FAILED(((GetLevelDesc_t)METHODE(t, TEX_GetLevelDesc))(t, 0, &d))) return NULL;
    if (d.Width != SCHRIFT_SEITE || d.Height != SCHRIFT_SEITE || !d.Pool) return NULL;
    if (SUCCEEDED(((GetPrivateData_t)METHODE(t, TEX_GetPrivateData))(t, &schrift_merker, &scharf, &laenge))) return laenge == sizeof(void *) ? scharf : NULL;
    schrift_laden();
    if (!schrift_laenge) return NULL;
    methode_tauschen(t, TEX_UnlockRect, neu_UnlockRect, FALSE);
    scharf = schrift_schluessel(t, &d, &schluessel) ? schrift_anlegen(dev, schluessel, d.Format) : NULL;
    if (scharf) ((SetPrivateData_t)METHODE(t, TEX_SetPrivateData))(t, &schrift_merker, scharf, sizeof(void *), 1 );
    else ((SetPrivateData_t)METHODE(t, TEX_SetPrivateData))(t, &schrift_merker, &d, 1, 0);
    return scharf;
}

static HRESULT WINAPI neu_SetTexture(void *dev, DWORD stufe, void *t)
{
    void *scharf = t && UMRECHNEN ? schrift_holen(dev, t) : NULL;
    HRESULT hr = ((SetTexture_t)original(dev, DEV_SetTexture))(dev, stufe, scharf ? scharf : t);
    loslassen(scharf);
    return hr;
}
