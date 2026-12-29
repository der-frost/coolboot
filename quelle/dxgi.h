#include "dxgi_klein.h"

typedef HRESULT (WINAPI *Fabrik_t)(const GUID *, void **);
typedef HRESULT (WINAPI *CreateSwapChain_t)(void *, void *, DXGI_SWAP_CHAIN_DESC *, void **);
typedef HRESULT (WINAPI *MakeWindowAssociation_t)(void *, HWND, UINT);
typedef HRESULT (WINAPI *KettePresent_t)(void *, UINT, UINT);
typedef HRESULT (WINAPI *SetFullscreenState_t)(void *, BOOL, void *);
typedef HRESULT (WINAPI *GetFullscreenState_t)(void *, BOOL *, void **);
typedef HRESULT (WINAPI *KetteGetDesc_t)(void *, DXGI_SWAP_CHAIN_DESC *);
typedef HRESULT (WINAPI *ResizeBuffers_t)(void *, UINT, UINT, UINT, DWORD, UINT);
typedef HRESULT (WINAPI *ResizeTarget_t)(void *, const DXGI_MODE_DESC *);
typedef HRESULT (WINAPI *GetContainingOutput_t)(void *, void **);

static void *kette;

static BOOL unsere_kette(void *k)
{
#ifdef SPIEL_ABSOLUTION
    return k && k == kette;
#else
    return z.aktiv && k == kette;
#endif
}

#define KETTE_VORNE 2
#define KETTE_STELLEN 64

static void *kette_echt(void *k, int stelle)
{
    return ((*(void ****)k)[-KETTE_VORNE])[stelle];
}

#ifdef SPIEL_ABSOLUTION
#include "absolution_bild.h"
#endif

static HRESULT WINAPI neu_KettePresent(void *k, UINT takt, UINT f)
{
    HRESULT hr;
    if (!unsere_kette(k)) return ((KettePresent_t)kette_echt(k, KETTE_Present))(k, takt, f);
    if (!(f & DXGI_PRESENT_TEST)) {
#ifdef SPIEL_ABSOLUTION
        abs_nachsehen();
#endif
        bild_vorbereiten();
        metro_bild_richten();
    }
    hr = ((KettePresent_t)kette_echt(k, KETTE_Present))(k, takt, f);
    return hr == DXGI_STATUS_OCCLUDED ? S_OK : hr;
}

#ifndef SPIEL_ABSOLUTION
static HRESULT WINAPI neu_SetFullscreenState(void *k, BOOL vollbild, void *ausgabe)
{
    return unsere_kette(k) ? S_OK : ((SetFullscreenState_t)kette_echt(k, KETTE_SetFullscreenState))(k, vollbild, ausgabe);
}

static HRESULT WINAPI neu_GetFullscreenState(void *k, BOOL *vollbild, void **ausgabe)
{
    if (!unsere_kette(k)) return ((GetFullscreenState_t)kette_echt(k, KETTE_GetFullscreenState))(k, vollbild, ausgabe);
    if (vollbild) *vollbild = TRUE;
    if (ausgabe && FAILED(((GetContainingOutput_t)METHODE(k, KETTE_GetContainingOutput))(k, ausgabe))) *ausgabe = NULL;
    return S_OK;
}

static HRESULT WINAPI neu_KetteGetDesc(void *k, DXGI_SWAP_CHAIN_DESC *d)
{
    HRESULT hr = ((KetteGetDesc_t)kette_echt(k, KETTE_GetDesc))(k, d);
    if (SUCCEEDED(hr) && d && unsere_kette(k)) {
        d->OutputWindow = z.fenster;
        d->Windowed = FALSE;
        d->Flags |= DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    }
    return hr;
}

static HRESULT WINAPI neu_ResizeBuffers(void *k, UINT puffer, UINT breite, UINT hoehe, DWORD format, UINT f)
{
    if (unsere_kette(k)) {
        if (!breite) breite = z.breite;
        if (!hoehe) hoehe = z.hoehe;
        if (breite != z.breite || hoehe != z.hoehe) vollbild_an(z.fenster, MonitorFromWindow(z.fenster, MONITOR_DEFAULTTONEAREST), breite, hoehe);
        f &= ~DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    }
    return ((ResizeBuffers_t)kette_echt(k, KETTE_ResizeBuffers))(k, puffer, breite, hoehe, format, f);
}

#endif

static HRESULT WINAPI neu_ResizeTarget(void *k, const DXGI_MODE_DESC *modus)
{
    return unsere_kette(k) ? S_OK : ((ResizeTarget_t)kette_echt(k, KETTE_ResizeTarget))(k, modus);
}

static BOOL kette_umbiegen(void *k)
{
    void **tabelle = *(void ***)k, **kopie = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (KETTE_VORNE + KETTE_STELLEN) * sizeof(void *));
    MEMORY_BASIC_INFORMATION ort;
    int i;

    if (!kopie) return FALSE;
    if (!VirtualQuery(tabelle, &ort, sizeof(ort))) return FALSE;
    kopie[0] = tabelle;
    for (i = -1; i < KETTE_STELLEN && (BYTE *)&tabelle[i + 1] <= (BYTE *)ort.BaseAddress + ort.RegionSize; i++) kopie[KETTE_VORNE + i] = tabelle[i];
    kopie += KETTE_VORNE;
    kopie[KETTE_Present] = neu_KettePresent;
    kopie[KETTE_SetFullscreenState] = neu_SetFullscreenState;
    kopie[KETTE_GetFullscreenState] = neu_GetFullscreenState;
    kopie[KETTE_GetDesc] = neu_KetteGetDesc;
    kopie[KETTE_ResizeBuffers] = neu_ResizeBuffers;
    kopie[KETTE_ResizeTarget] = neu_ResizeTarget;
    *(void ***)k = kopie;
    return TRUE;
}

#ifndef SPIEL_ABSOLUTION
static HRESULT WINAPI neu_CreateSwapChain(void *fabrik, void *geraet, DXGI_SWAP_CHAIN_DESC *wunsch, void **ergebnis)
{
    CreateSwapChain_t alt = (CreateSwapChain_t)original(fabrik, FAB_CreateSwapChain);
    BOOL vorher = z.aktiv;
    DXGI_SWAP_CHAIN_DESC d;
    HRESULT hr;

    if (!wunsch || !ergebnis || innen == GetCurrentThreadId()) return alt(fabrik, geraet, wunsch, ergebnis);
    if (wunsch->Windowed) {
        if (wunsch->OutputWindow == z.fenster) vollbild_aus();
        return alt(fabrik, geraet, wunsch, ergebnis);
    }

    d = *wunsch;
    if (!d.BufferDesc.Width || !d.BufferDesc.Height) {
        RECT r = { 0, 0, 0, 0 };
        neu_GetClientRect(d.OutputWindow, &r);
        d.BufferDesc.Width = r.right;
        d.BufferDesc.Height = r.bottom;
    }
    if (!vollbild_an(d.OutputWindow, MonitorFromWindow(d.OutputWindow, MONITOR_DEFAULTTONEAREST), d.BufferDesc.Width, d.BufferDesc.Height))
        return alt(fabrik, geraet, wunsch, ergebnis);
    d.BufferDesc.HzOben = d.BufferDesc.HzUnten = 0;
    d.BufferDesc.Zeilen = d.BufferDesc.Skalierung = 0;
    d.OutputWindow = z.bild;
    d.Windowed = TRUE;
    d.Flags &= ~DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;

    hr = alt(fabrik, geraet, &d, ergebnis);
    if (FAILED(hr) || !*ergebnis) {
        if (!vorher) vollbild_aus();
        return hr;
    }
    kette = *ergebnis;
    kette_umbiegen(kette);
    ((MakeWindowAssociation_t)METHODE(fabrik, FAB_MakeWindowAssociation))(fabrik, z.fenster, 1 | 2);
    metro_bild_richten();
    return hr;
}

static void dxgi_umbiegen(void)
{
    HMODULE dll = GetModuleHandleA("dxgi.dll");
    Fabrik_t anlegen;
    void *fabrik = NULL;

    if (!dll || !spiel_schaltet_selbst()) return;
    anlegen = (Fabrik_t)export_suchen(dll, "CreateDXGIFactory");
    if (!anlegen || FAILED(anlegen(&dxgi_fabrik, &fabrik)) || !fabrik) return;
    methode_tauschen(fabrik, FAB_CreateSwapChain, neu_CreateSwapChain, FALSE);
    ((DiOhne_t)METHODE(fabrik, 2 ))(fabrik);
}
#endif
