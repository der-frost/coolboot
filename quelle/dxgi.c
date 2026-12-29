#define ALS_DXGI
#include "d3d9.c"

static BOOL dxgi_angefangen;

static SIZE_T einstellung_laenge;
static const char *einstellung;

static void *dxgi_echt(const char *name)
{
    typedef void (WINAPI *Einstellung_t)(SIZE_T, const char *);
    void *funktion = echt(name);
    if (funktion && einstellung) {
        Einstellung_t weiter = (Einstellung_t)echt("SetAppCompatStringPointer");
        const char *text = einstellung;
        einstellung = NULL;
        if (weiter) weiter(einstellung_laenge, text);
    }
    return funktion;
}

EXPORT(void, SetAppCompatStringPointer, (SIZE_T laenge, const char *text))
{
    einstellung_laenge = laenge;
    einstellung = text;
}

static void dxgi_einhaengen(void *fabrik)
{
    if (!spiel_schaltet_selbst()) return;
    methode_tauschen(fabrik, FAB_CreateSwapChain, neu_CreateSwapChain, FALSE);
    if (dxgi_angefangen) return;
    dxgi_angefangen = TRUE;
    im_speicher_bleiben();
    spiel_anpassen();
    eingabe_umbiegen();
    umbiegen();
}

static HRESULT dxgi_fertig(HRESULT hr, void **fabrik)
{
    if (SUCCEEDED(hr) && fabrik && *fabrik) dxgi_einhaengen(*fabrik);
    return hr;
}

EXPORT(HRESULT, CreateDXGIFactory, (const GUID *art, void **fabrik))
{
    Fabrik_t alt = (Fabrik_t)dxgi_echt("CreateDXGIFactory");
    return alt ? dxgi_fertig(alt(art, fabrik), fabrik) : E_FAIL;
}

EXPORT(HRESULT, CreateDXGIFactory1, (const GUID *art, void **fabrik))
{
    Fabrik_t alt = (Fabrik_t)dxgi_echt("CreateDXGIFactory1");
    return alt ? dxgi_fertig(alt(art, fabrik), fabrik) : E_FAIL;
}

EXPORT(HRESULT, CreateDXGIFactory2, (UINT f, const GUID *art, void **fabrik))
{
    typedef HRESULT (WINAPI *Fabrik2_t)(UINT, const GUID *, void **);
    Fabrik2_t alt = (Fabrik2_t)dxgi_echt("CreateDXGIFactory2");
    return alt ? dxgi_fertig(alt(f, art, fabrik), fabrik) : E_FAIL;
}

#define WEITER(name) \
    static void *ziel_##name; \
    __declspec(dllexport) void name(void) { if (!ziel_##name) ziel_##name = dxgi_echt(#name); __asm__("leave\n\tjmp *%0" : : "m"(ziel_##name)); }

WEITER(ApplyCompatResolutionQuirking)
WEITER(CompatString)
WEITER(CompatValue)
WEITER(DXGID3D10CreateDevice)
WEITER(DXGID3D10CreateLayeredDevice)
WEITER(DXGID3D10GetLayeredDeviceSize)
WEITER(DXGID3D10RegisterLayers)
WEITER(DXGIDeclareAdapterRemovalSupport)
WEITER(DXGIDisableVBlankVirtualization)
WEITER(DXGIDumpJournal)
WEITER(DXGIGetDebugInterface1)
WEITER(DXGIReportAdapterConfiguration)
WEITER(PIXBeginCapture)
WEITER(PIXEndCapture)
WEITER(PIXGetCaptureState)
WEITER(UpdateHMDEmulationStatus)
