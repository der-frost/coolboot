#define TON_EIGENER ((HANDLE)(LONG_PTR)-1)
typedef UINT (WINAPI *TonSetzen_t)(HANDLE, DWORD);
typedef UINT (WINAPI *TonLesen_t)(HANDLE, DWORD *);

static BOOL spiel_zu_leise(void)
{
    static int antwort = -1;
    if (antwort < 0) antwort = spiel_ist_in(spiele_zu_leise, ANZAHL(spiele_zu_leise));
    return antwort;
}

static UINT WINAPI neu_waveOutSetVolume(HANDLE geraet, DWORD wert)
{
    return 0;
}

static void ton_aufdrehen(void)
{
    static HMODULE winmm;
    DWORD wert = 0;

    if (!winmm) winmm = LoadLibraryA("winmm.dll");
    if (!winmm || (!((TonLesen_t)export_suchen(winmm, "waveOutGetVolume"))(TON_EIGENER, &wert) && wert == 0xFFFFFFFF)) return;
    ((TonSetzen_t)export_suchen(winmm, "waveOutSetVolume"))(TON_EIGENER, 0xFFFFFFFF);
}

static void ton_nachsehen(void)
{
    static DWORD zuletzt;
    static int wie_oft;
    DWORD jetzt = GetTickCount();

    if (wie_oft >= 60 || !spiel_zu_leise() || (wie_oft && jetzt - zuletzt < 1000)) return;
    zuletzt = jetzt;
    wie_oft++;
    ton_aufdrehen();
}
