static BOOL abs_exklusiv;

static BOOL abs_hauptfenster(HWND h)
{
    WCHAR titel[40];
    if (z.fenster && IsWindow(z.fenster)) return h == z.fenster;
    return GetWindowTextW(h, titel, ANZAHL(titel)) && !wcscmp(titel, L"Hitman: Absolution");
}

static BOOL abs_voll(HWND h)
{
    if (abs_passt()) return ABS_VOLLBILD != 0;
    return abs_stil_voll(z.aktiv && h == z.fenster ? z.stil_spiel : GetWindowLongA(h, GWL_STYLE));
}

static void abs_nachsehen(void)
{
    static DWORD zuletzt;
    DWORD jetzt = GetTickCount();
    DXGI_SWAP_CHAIN_DESC d;
    RECT r, bild;

    if (z.aktiv || jetzt - zuletzt < 100 || !z.fenster || IsIconic(z.fenster)) return;
    zuletzt = jetzt;
    if (abs_stil_voll(GetWindowLongA(z.fenster, GWL_STYLE))) {
        if (SUCCEEDED(((KetteGetDesc_t)kette_echt(kette, KETTE_GetDesc))(kette, &d)))
            abs_auftrag(z.fenster, TRUE, d.BufferDesc.Width, d.BufferDesc.Height);
        return;
    }
    if (GetClientRect(z.fenster, &r) && GetClientRect(z.bild, &bild) && !EqualRect(&r, &bild)) abs_auftrag(z.fenster, FALSE, 0, 0);
}

static HRESULT WINAPI neu_SetFullscreenState(void *k, BOOL vollbild, void *ausgabe)
{
    if (!unsere_kette(k)) return ((SetFullscreenState_t)kette_echt(k, KETTE_SetFullscreenState))(k, vollbild, ausgabe);
    abs_exklusiv = vollbild;
    return S_OK;
}

#define AUSGABE_GetGammaControlCapabilities 13

typedef struct {
    BOOL ScaleAndOffsetSupported;
    float Max, Min;
    UINT NumGammaControlPoints;
    float Positionen[1025];
} DXGI_GAMMA_CONTROL_CAPABILITIES;

static HRESULT WINAPI neu_GetGammaControlCapabilities(void *ausgabe, DXGI_GAMMA_CONTROL_CAPABILITIES *was)
{
    if (!was) return E_INVALIDARG;
    memset(was, 0, sizeof(*was));
    return S_OK;
}

static void ausgabe_umbiegen(void *ausgabe)
{
    static void **von, **zu;
    void **tabelle = *(void ***)ausgabe, **kopie;
    MEMORY_BASIC_INFORMATION ort;
    int i;

    if (tabelle[AUSGABE_GetGammaControlCapabilities] == neu_GetGammaControlCapabilities) return;
    if (tabelle != von) {
        if (!VirtualQuery(tabelle, &ort, sizeof(ort))) return;
        kopie = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (KETTE_VORNE + KETTE_STELLEN) * sizeof(void *));
        if (!kopie) return;
        kopie[0] = tabelle;
        for (i = -1; i < KETTE_STELLEN && (BYTE *)&tabelle[i + 1] <= (BYTE *)ort.BaseAddress + ort.RegionSize; i++) kopie[KETTE_VORNE + i] = tabelle[i];
        kopie[KETTE_VORNE + AUSGABE_GetGammaControlCapabilities] = neu_GetGammaControlCapabilities;
        zu = kopie + KETTE_VORNE;
        von = tabelle;
    }
    *(void ***)ausgabe = zu;
}

static HRESULT WINAPI neu_GetContainingOutput(void *k, void **ausgabe)
{
    HRESULT hr = ((GetContainingOutput_t)kette_echt(k, KETTE_GetContainingOutput))(k, ausgabe);
    if (SUCCEEDED(hr) && ausgabe && *ausgabe && unsere_kette(k)) ausgabe_umbiegen(*ausgabe);
    return hr;
}

static HRESULT WINAPI neu_GetFullscreenState(void *k, BOOL *vollbild, void **ausgabe)
{
    HRESULT hr = ((GetFullscreenState_t)kette_echt(k, KETTE_GetFullscreenState))(k, vollbild, ausgabe);
    if (!unsere_kette(k) || FAILED(hr) || !abs_exklusiv) return hr;
    if (vollbild) *vollbild = TRUE;
    if (ausgabe && !*ausgabe && FAILED(((GetContainingOutput_t)METHODE(k, KETTE_GetContainingOutput))(k, ausgabe))) *ausgabe = NULL;
    return hr;
}

static HRESULT WINAPI neu_KetteGetDesc(void *k, DXGI_SWAP_CHAIN_DESC *d)
{
    HRESULT hr = ((KetteGetDesc_t)kette_echt(k, KETTE_GetDesc))(k, d);
    if (SUCCEEDED(hr) && d && unsere_kette(k)) {
        d->OutputWindow = z.fenster;
        d->Windowed = !abs_exklusiv;
        d->Flags |= DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    }
    return hr;
}

static HRESULT WINAPI neu_ResizeBuffers(void *k, UINT puffer, UINT breite, UINT hoehe, DWORD format, UINT f)
{
    if (unsere_kette(k)) {
        RECT r;
        if ((!breite || !hoehe) && neu_GetClientRect(z.fenster, &r)) {
            if (!breite) breite = r.right;
            if (!hoehe) hoehe = r.bottom;
        }
        if (abs_voll(z.fenster)) abs_auftrag(z.fenster, TRUE, breite, hoehe);
        f &= ~DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    }
    return ((ResizeBuffers_t)kette_echt(k, KETTE_ResizeBuffers))(k, puffer, breite, hoehe, format, f);
}

static BOOL kette_umbiegen(void *k);

static HRESULT WINAPI neu_CreateSwapChain(void *fabrik, void *geraet, DXGI_SWAP_CHAIN_DESC *wunsch, void **ergebnis)
{
    CreateSwapChain_t alt = (CreateSwapChain_t)original(fabrik, FAB_CreateSwapChain);
    DXGI_SWAP_CHAIN_DESC d;
    HRESULT hr;

    if (!wunsch || !ergebnis || !abs_hauptfenster(wunsch->OutputWindow)) return alt(fabrik, geraet, wunsch, ergebnis);
    d = *wunsch;
    if (!d.BufferDesc.Width || !d.BufferDesc.Height) {
        RECT r = { 0, 0, 0, 0 };
        neu_GetClientRect(d.OutputWindow, &r);
        d.BufferDesc.Width = r.right;
        d.BufferDesc.Height = r.bottom;
    }
    abs_leer = TRUE;
    if (!abs_auftrag(d.OutputWindow, abs_voll(d.OutputWindow), d.BufferDesc.Width, d.BufferDesc.Height)) {
        abs_leer = FALSE;
        return alt(fabrik, geraet, wunsch, ergebnis);
    }
    d.BufferDesc.HzOben = d.BufferDesc.HzUnten = 0;
    d.BufferDesc.Zeilen = d.BufferDesc.Skalierung = 0;
    d.OutputWindow = z.bild;
    d.Windowed = TRUE;
    d.Flags &= ~DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;

    hr = alt(fabrik, geraet, &d, ergebnis);
    if (FAILED(hr) || !*ergebnis) return hr;
    abs_exklusiv = !wunsch->Windowed;
    kette = *ergebnis;
    if (kette_umbiegen(kette)) (*(void ***)kette)[KETTE_GetContainingOutput] = neu_GetContainingOutput;
    ((MakeWindowAssociation_t)METHODE(fabrik, FAB_MakeWindowAssociation))(fabrik, z.fenster, 1 | 2);
    return hr;
}
