#ifdef SPIEL_CONTRACTS
#define NUR_ANHEBEN TRUE
#else
#define NUR_ANHEBEN FALSE
#endif

enum { DEV_GetDeviceCaps = 7, DEV_LesenSampler = 68, DEV_SetzenSampler = 69, FI_MIN = 6, FI_MIP = 7, FI_HOECHSTENS = 10, FI_LINEAR = 2, FI_ANISOTROP = 3 };

typedef HRESULT (WINAPI *FiCaps_t)(void *, DWORD *);
typedef HRESULT (WINAPI *FiLesen_t)(void *, DWORD, DWORD, DWORD *);
typedef HRESULT (WINAPI *FiSetzen_t)(void *, DWORD, DWORD, DWORD);

static struct {
    DWORD stufe;
    BOOL aufzeichnen;
    DWORD min[16], mip[16];
} fi;

static BOOL fi_gilt(void)
{
#ifdef SPIEL_MAFIA
    return ist_mafia() && !mf_mit_patch();
#elif defined(SPIEL_DARKSECTOR)
    return ist_darksector();
#elif defined(SPIEL_SPACEMARINE)
    return ist_spacemarine();
#else
    return ist_contracts();
#endif
}

static DWORD fi_lesen(void *dev, DWORD sampler, DWORD was)
{
    DWORD wert;
    if (SUCCEEDED(((FiLesen_t)METHODE(dev, DEV_LesenSampler))(dev, sampler, was, &wert))) return wert;
    return was == FI_MIN ? fi.min[sampler] : fi.mip[sampler];
}

static HRESULT WINAPI fi_SetSamplerState(void *dev, DWORD sampler, DWORD was, DWORD wert)
{
    FiSetzen_t alt = (FiSetzen_t)original(dev, DEV_SetzenSampler);
    HRESULT hr;
    DWORD min, soll;

    if (!fi.stufe || sampler > 15) return alt(dev, sampler, was, wert);
    if (was == FI_HOECHSTENS) return alt(dev, sampler, was, fi.stufe);
    if (NUR_ANHEBEN || fi.aufzeichnen || (was != FI_MIN && was != FI_MIP)) return alt(dev, sampler, was, wert);

    if (was == FI_MIN) {
        if (wert == FI_LINEAR || wert == FI_ANISOTROP) wert = fi_lesen(dev, sampler, FI_MIP) ? FI_ANISOTROP : FI_LINEAR;
        fi.min[sampler] = wert;
        return alt(dev, sampler, was, wert);
    }
    fi.mip[sampler] = wert;
    hr = alt(dev, sampler, was, wert);
    min = fi_lesen(dev, sampler, FI_MIN);
    soll = wert ? FI_ANISOTROP : FI_LINEAR;
    if (SUCCEEDED(hr) && min != soll && (min == FI_LINEAR || min == FI_ANISOTROP)) {
        fi.min[sampler] = soll;
        alt(dev, sampler, FI_MIN, soll);
    }
    return hr;
}

static void fi_geraet(void *dev)
{
    DWORD caps[128];
    FiSetzen_t alt = (FiSetzen_t)original(dev, DEV_SetzenSampler);
    int i;

    fi.stufe = 0;
    fi.aufzeichnen = FALSE;
    for (i = 0; i < 16; i++) { fi.min[i] = 1; fi.mip[i] = 0; }
    if (!alt || !fi_gilt()) return;
    memset(caps, 0, sizeof(caps));
    if (FAILED(((FiCaps_t)METHODE(dev, DEV_GetDeviceCaps))(dev, caps))) return;
    if (!(caps[9] & 0x20000) || !(caps[16] & 0x400) || caps[27] < 2) return;
    fi.stufe = caps[27] < 16 ? caps[27] : 16;
    for (i = 0; i < 16; i++) alt(dev, i, FI_HOECHSTENS, fi.stufe);
}
