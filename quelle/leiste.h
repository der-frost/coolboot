static UINT leiste_meldung;

static DWORD WINAPI leiste_bescheid_sagen(void *fenster)
{
    typedef HRESULT (WINAPI *Anfangen_t)(void *);
    typedef HRESULT (WINAPI *Anlegen_t)(const GUID *, void *, DWORD, const GUID *, void **);
    typedef void (WINAPI *Aufhoeren_t)(void);
    typedef HRESULT (WINAPI *Ohne_t)(void *);
    typedef HRESULT (WINAPI *Bildschirmgross_t)(void *, HWND, BOOL);
    static const GUID klasse = { 0x56FDF344, 0xFD6D, 0x11D0, { 0x95, 0x8A, 0x00, 0x60, 0x97, 0xC9, 0xA0, 0x90 } };
    static const GUID fassung = { 0x602D4995, 0xB13A, 0x429B, { 0xA6, 0x6E, 0x19, 0x35, 0xE4, 0x4F, 0x43, 0x17 } };
    HMODULE ole = LoadLibraryA("ole32.dll");
    Anfangen_t anfangen = ole ? (Anfangen_t)GetProcAddress(ole, "CoInitialize") : NULL;
    Anlegen_t anlegen = ole ? (Anlegen_t)GetProcAddress(ole, "CoCreateInstance") : NULL;
    Aufhoeren_t aufhoeren = ole ? (Aufhoeren_t)GetProcAddress(ole, "CoUninitialize") : NULL;
    void *leiste = NULL;

    if (!anfangen || !anlegen || !aufhoeren || FAILED(anfangen(NULL))) return 1;
    if (SUCCEEDED(anlegen(&klasse, NULL, 1 , &fassung, &leiste)) && leiste) {
        if (SUCCEEDED(((Ohne_t)METHODE(leiste, 3 ))(leiste))) ((Bildschirmgross_t)METHODE(leiste, 8 ))(leiste, (HWND)fenster, TRUE);
        ((Ohne_t)METHODE(leiste, 2 ))(leiste);
    }
    aufhoeren();
    return 0;
}

static void leiste_anstossen(void)
{
    int b = z.schirm.right - z.schirm.left, h = z.schirm.bottom - z.schirm.top, i;
    if (MIT_RAHMEN || park.fenster) return;
    z.eigene_aenderung = TRUE;
    for (i = 1; i >= 0; i--) SetWindowPos(z.fenster, NULL, z.schirm.left, z.schirm.top, b, h - i, SWP_NOZORDER | SWP_NOACTIVATE);
    z.eigene_aenderung = FALSE;
}

static void leiste_nachsehen(void)
{
    static const DWORD wann[] = { 500, 3000 };
    static HWND vorn;
    static DWORD seit;
    static int schritt;
    HANDLE thread;

    if (!spiel_schaltet_selbst() || MIT_RAHMEN) return;
    if (park.fenster || wirklich_vorn() != z.fenster) {
        vorn = NULL;
        return;
    }
    if (vorn != z.fenster) {
        vorn = z.fenster;
        seit = GetTickCount();
        schritt = 0;
        thread = CreateThread(NULL, 0, leiste_bescheid_sagen, z.fenster, 0, NULL);
        if (thread) CloseHandle(thread);
    }
    if (schritt == ANZAHL(wann) || GetTickCount() - seit < wann[schritt]) return;
    schritt++;
    if (!leiste_meldung) leiste_meldung = RegisterWindowMessageA("DXWND_ALTERNATIVE_LEISTE");
    if (leiste_meldung) PostMessageA(z.fenster, leiste_meldung, 0, 0);
}
