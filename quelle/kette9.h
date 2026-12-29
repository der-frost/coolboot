typedef HRESULT (WINAPI *GetSwapChain_t)(void *, UINT, void **);
typedef HRESULT (WINAPI *Huelle0_t)(void *);
typedef HRESULT (WINAPI *Huelle1_t)(void *, void *);
typedef HRESULT (WINAPI *Huelle2_t)(void *, void *, void *);
typedef HRESULT (WINAPI *Huelle3_t)(void *, UINT, DWORD, void **);
typedef HRESULT (WINAPI *Huelle5_t)(void *, const RECT *, const RECT *, HWND, const void *, DWORD);

typedef struct { void **tabelle; void *echt; } Huelle;

#define HUELLE_ECHT(stelle, art) ((art)METHODE(h->echt, stelle))

static HRESULT WINAPI huelle_QueryInterface(Huelle *h, void *was, void *ziel) { return HUELLE_ECHT(0, Huelle2_t)(h->echt, was, ziel); }
static HRESULT WINAPI huelle_AddRef(Huelle *h) { return HUELLE_ECHT(1, Huelle0_t)(h->echt); }
static HRESULT WINAPI huelle_Release(Huelle *h) { return HUELLE_ECHT(2, Huelle0_t)(h->echt); }
static HRESULT WINAPI huelle_GetFrontBufferData(Huelle *h, void *ziel) { return HUELLE_ECHT(4, Huelle1_t)(h->echt, ziel); }
static HRESULT WINAPI huelle_GetBackBuffer(Huelle *h, UINT i, DWORD art, void **ziel) { return HUELLE_ECHT(5, Huelle3_t)(h->echt, i, art, ziel); }
static HRESULT WINAPI huelle_GetRasterStatus(Huelle *h, void *ziel) { return HUELLE_ECHT(6, Huelle1_t)(h->echt, ziel); }
static HRESULT WINAPI huelle_GetDisplayMode(Huelle *h, void *ziel) { return HUELLE_ECHT(7, Huelle1_t)(h->echt, ziel); }
static HRESULT WINAPI huelle_GetDevice(Huelle *h, void *ziel) { return HUELLE_ECHT(8, Huelle1_t)(h->echt, ziel); }
static HRESULT WINAPI huelle_GetPresentParameters(Huelle *h, void *ziel) { return HUELLE_ECHT(9, Huelle1_t)(h->echt, ziel); }

static HRESULT WINAPI huelle_Present(Huelle *h, const RECT *von, const RECT *nach, HWND ziel, const void *teil, DWORD f)
{
    HRESULT hr;
    bild_vorbereiten();
    nur_ganzes_bild(&von, &nach, &teil);
    einblendung(TRUE);
    hr = HUELLE_ECHT(3, Huelle5_t)(h->echt, von, nach, ziel_umrechnen(ziel), teil, f);
    einblendung(FALSE);
    return hr;
}

static HRESULT WINAPI neu_GetSwapChain(void *dev, UINT nummer, void **ziel)
{
    static void *tabelle[] = { huelle_QueryInterface, huelle_AddRef, huelle_Release, huelle_Present, huelle_GetFrontBufferData, huelle_GetBackBuffer,
        huelle_GetRasterStatus, huelle_GetDisplayMode, huelle_GetDevice, huelle_GetPresentParameters };
    static Huelle huelle;
    BYTE *wer = ((BYTE **)&dev)[-1], *exe = (BYTE *)GetModuleHandleA(NULL);
    HRESULT hr = ((GetSwapChain_t)original(dev, DEV_GetSwapChain))(dev, nummer, ziel);

    if (FAILED(hr) || nummer || !*ziel || !z.aktiv) return hr;
    if (wer < exe || wer >= exe + ((IMAGE_NT_HEADERS *)(exe + ((IMAGE_DOS_HEADER *)exe)->e_lfanew))->OptionalHeader.SizeOfImage) return hr;
    huelle.tabelle = tabelle;
    huelle.echt = *ziel;
    *ziel = &huelle;
    return hr;
}
