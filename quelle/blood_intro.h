static DWORD bi_film;

static BOOL bi_intro(const char *name)
{
    static const char *weg[] = { "/gfxlogo.bik", "/intro_bi.bik" };
    int i, l = lstrlenA(name);
    for (i = 0; i < ANZAHL(weg); i++) if (l >= lstrlenA(weg[i]) && !lstrcmpiA(name + l - lstrlenA(weg[i]), weg[i])) return TRUE;
    return FALSE;
}

static DWORD __attribute__((fastcall)) bi_oeffnen(BYTE *film, DWORD leer)
{
    if (!bi_intro((char *)film + 0xAC)) return ((PadRuf0_t)bi_film)(film, leer);
    film[0x1B2] = 1;
    return 0;
}

static void blood_intro_einbauen(void)
{
    DWORD neu = (DWORD)bi_oeffnen;
    BYTE *f, *zahl;

    if (!INTRO_WEG || bi_film) return;
    f = h2_suchen("83 EC 18 56 57 8B F1 8B 0D ? ? ? ? 6A 00 89 35 ? ? ? ? 8B 01 8D BE AC 00 00 00 57 FF 50 38 84 C0 75 0D 5F C6 86 B2 01 00 00 01");
    zahl = f ? h2_zahl_suchen((DWORD)f) : NULL;
    if (!zahl) return;
    bi_film = (DWORD)f;
    if (!exe_schreiben(zahl, &neu, 4)) bi_film = 0;
}
