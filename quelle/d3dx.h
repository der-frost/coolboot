static HMODULE WINAPI d3dx_LoadLibraryA(LPCSTR name)
{
    BOOL gemeint = name && !lstrcmpiA(name, "d3dx9_43.dll");
    HMODULE m = gemeint && EIGENES_D3DX ? NULL : LoadLibraryA(name);
    return !m && gemeint ? (HMODULE)eigene_dll : m;
}

static HMODULE WINAPI d3dx_LoadLibraryW(LPCWSTR name)
{
    BOOL gemeint = name && !lstrcmpiW(name, L"d3dx9_43.dll");
    HMODULE m = gemeint && EIGENES_D3DX ? NULL : LoadLibraryW(name);
    return !m && gemeint ? (HMODULE)eigene_dll : m;
}

static Ersatz d3dx_ersatz[] = {
    { "kernel32.dll", "LoadLibraryA", d3dx_LoadLibraryA },
    { "kernel32.dll", "LoadLibraryW", d3dx_LoadLibraryW },
};

static void d3dx_umbiegen(void)
{
    HMODULE d3d8 = spiel_mit_direct3d8() ? GetModuleHandleA("d3d8.dll") : NULL;
    if (!d3d8) return;
    originale_suchen(d3dx_ersatz, ANZAHL(d3dx_ersatz));
    importe_tauschen(d3d8, d3dx_ersatz, ANZAHL(d3dx_ersatz));
}

static void *shader_funktion(const char *name)
{
    static HMODULE dll;
    if (!dll) dll = LoadLibraryA("d3dcompiler_47.dll");
    return dll ? (void *)GetProcAddress(dll, name) : NULL;
}

EXPORT(HRESULT, D3DXAssembleShader, (LPCSTR text, UINT laenge, const void *makros, void *einbinden, DWORD f, void **shader, void **fehler))
{
    typedef HRESULT (WINAPI *D3DAssemble_t)(LPCSTR, SIZE_T, LPCSTR, const void *, void *, UINT, void **, void **);
    D3DAssemble_t bauen = (D3DAssemble_t)shader_funktion("D3DAssemble");
    return bauen ? bauen(text, laenge, NULL, makros, einbinden, f, shader, fehler) : E_FAIL;
}

EXPORT(HRESULT, D3DXDisassembleShader, (const DWORD *shader, BOOL farbig, LPCSTR kommentar, void **text))
{
    typedef HRESULT (WINAPI *D3DDisassemble_t)(const void *, SIZE_T, UINT, LPCSTR, void **);
    D3DDisassemble_t lesen = (D3DDisassemble_t)shader_funktion("D3DDisassemble");
    const DWORD *ende = shader;

    if (!lesen || !shader) return E_FAIL;
    while (*ende != 0x0000FFFF) ende += (*ende & 0xFFFF) == 0xFFFE && ende != shader ? 1 + (*ende >> 16 & 0x7FFF) : 1;
    return lesen(shader, (ende + 1 - shader) * sizeof(DWORD), 0, kommentar, text);
}

static int zeilenbreite(DWORD format, int breite, int *blockhoehe)
{
    *blockhoehe = 1;
    switch (format) {
    case 0x31545844: *blockhoehe = 4; return (breite + 3) / 4 * 8;
    case 0x32545844: case 0x33545844: case 0x34545844: case 0x35545844: *blockhoehe = 4; return (breite + 3) / 4 * 16;
    case 21: case 22: case 31: case 32: case 33: case 34: case 35: case 62: case 63: case 64: case 67: return breite * 4;
    case 20: return breite * 3;
    case 23: case 24: case 25: case 26: case 29: case 30: case 40: case 51: case 60: case 61: return breite * 2;
    case 27: case 28: case 41: case 50: case 52: return breite;
    }
    return 0;
}

static void *lesbare_kopie(void *flaeche, UINT breite, UINT hoehe, DWORD format)
{
    typedef HRESULT (WINAPI *GetDevice_t)(void *, void **);
    typedef HRESULT (WINAPI *GetRenderTargetData_t)(void *, void *, void *);
    typedef HRESULT (WINAPI *CreateOffscreenPlainSurface_t)(void *, UINT, UINT, DWORD, DWORD, void **, HANDLE *);
    typedef ULONG (WINAPI *Loslassen_t)(void *);
    void *dev = NULL, *kopie = NULL;

    if (FAILED(((GetDevice_t)METHODE(flaeche, 3))(flaeche, &dev)) || !dev) return NULL;
    if (SUCCEEDED(((CreateOffscreenPlainSurface_t)METHODE(dev, 36))(dev, breite, hoehe, format, 2 , &kopie, NULL)) && kopie
        && FAILED(((GetRenderTargetData_t)METHODE(dev, 32))(dev, flaeche, kopie))) {
        ((Loslassen_t)METHODE(kopie, 2))(kopie);
        kopie = NULL;
    }
    ((Loslassen_t)METHODE(dev, 2))(dev);
    return kopie;
}

EXPORT(HRESULT, D3DXLoadSurfaceFromSurface, (void *ziel, const void *zielfarben, const RECT *nach, void *quelle, const void *farben, const RECT *von, DWORD filter, DWORD schluessel))
{
    typedef struct { DWORD Format, Type, Usage, Pool, MultiSampleType, MultiSampleQuality; UINT Width, Height; } Flaeche;
    typedef struct { INT Pitch; BYTE *pBits; } Zeilen;
    typedef HRESULT (WINAPI *GetDesc_t)(void *, Flaeche *);
    typedef HRESULT (WINAPI *LockRect_t)(void *, Zeilen *, const RECT *, DWORD);
    typedef HRESULT (WINAPI *UnlockRect_t)(void *);
    typedef ULONG (WINAPI *Loslassen_t)(void *);
    Flaeche dz, dq;
    Zeilen zz, zq;
    void *kopie = NULL, *klein = NULL;
    HRESULT hr;
    int breite, hoch, i;

    if (!ziel || !quelle || !nach || !von) return E_FAIL;
    if (klein = kleine_kopie(quelle)) quelle = klein;
    breite = 0;
    if (SUCCEEDED(((GetDesc_t)METHODE(ziel, 12))(ziel, &dz)) && SUCCEEDED(((GetDesc_t)METHODE(quelle, 12))(quelle, &dq)) && dz.Format == dq.Format
        && von->right - von->left == nach->right - nach->left && von->bottom - von->top == nach->bottom - nach->top)
        breite = zeilenbreite(dz.Format, von->right - von->left, &hoch);
    if (!breite) {
        loslassen(klein);
        return E_FAIL;
    }
    if (dq.Usage & 1 ) {
        kopie = lesbare_kopie(quelle, dq.Width, dq.Height, dq.Format);
        if (kopie) quelle = kopie;
    }
    hr = ((LockRect_t)METHODE(quelle, 13))(quelle, &zq, von, 0x10 );
    if (SUCCEEDED(hr)) {
        hr = ((LockRect_t)METHODE(ziel, 13))(ziel, &zz, nach, 0);
        if (SUCCEEDED(hr)) {
            for (i = 0; i < (von->bottom - von->top + hoch - 1) / hoch; i++) memcpy(zz.pBits + i * zz.Pitch, zq.pBits + i * zq.Pitch, breite);
            ((UnlockRect_t)METHODE(ziel, 14))(ziel);
        }
        ((UnlockRect_t)METHODE(quelle, 14))(quelle);
    }
    if (kopie) ((Loslassen_t)METHODE(kopie, 2))(kopie);
    loslassen(klein);
    return hr;
}
