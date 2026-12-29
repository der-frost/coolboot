#define SEITE_SPIEL 1
#define SEITE_GESPRAECH 12
#ifdef _WIN64
#define SEITE_LADEN 29
#else
#define SEITE_LADEN 28
#endif

#define JA(antwort) (((antwort) & 0xFF) != 0)
typedef int (*RisenFrage_t)(void);
typedef void *(*RisenHolen_t)(void);
#ifdef _WIN64
#define FUER(objekt) objekt
typedef int (*RisenZahl_t)(void *);
typedef int (*RisenSichtbar_t)(void *, int);
typedef void *(*RisenNummer_t)(void *, int);
typedef const char **(*RisenName_t)(void *);
#else
#define FUER(objekt) objekt, 0
typedef int (__attribute__((fastcall)) *RisenZahl_t)(void *, int leer);
typedef int (__attribute__((fastcall)) *RisenSichtbar_t)(void *, int leer, int);
typedef void *(__attribute__((fastcall)) *RisenNummer_t)(void *, int leer, int);
typedef const char **(__attribute__((fastcall)) *RisenName_t)(void *, int leer);
#endif

static struct {
    void *bereit, *verwaltung, *anzahl, *modul, *name;
    void *tabelle, *system, *blaettert, *sichtbar, *seite;
} risen;

static UINT risen_meldung;
static volatile LONG risen_gefragt;
static volatile LONG risen_spielt;

#ifdef _WIN64
#define NAME(bit64, bit32) bit64
#else
#define NAME(bit64, bit32) bit32
#endif

static BOOL risen_finden(void)
{
    static int passt = -1;
    HMODULE engine, game;

    if (passt >= 0) return passt;
    if (!spiel_ist_in(spiele_mit_seiten, ANZAHL(spiele_mit_seiten))) return passt = FALSE;
    engine = GetModuleHandleA("Engine.dll");
    game = GetModuleHandleA("Game.dll");
    if (!engine || !game) return FALSE;
    risen.bereit = export_suchen(engine, NAME("?IsInitialised@eCApplication@@SA_NXZ", "?IsInitialised@eCApplication@@SG_NXZ"));
    risen.verwaltung = export_suchen(engine, NAME("?GetInstance@eCModuleAdmin@@SAAEAV1@XZ", "?GetInstance@eCModuleAdmin@@SGAAV1@XZ"));
    risen.anzahl = export_suchen(engine, NAME("?GetModuleCount@eCModuleAdmin@@QEBAHXZ", "?GetModuleCount@eCModuleAdmin@@QBEHXZ"));
    risen.modul = export_suchen(engine, NAME("?GetModule@eCModuleAdmin@@QEBAPEAVeCEngineComponentBase@@H@Z", "?GetModule@eCModuleAdmin@@QBEPAVeCEngineComponentBase@@H@Z"));
    risen.name = export_suchen(engine, NAME("?GetName@eCGuiWindow2@@QEBAAEBVbCString@@XZ", "?GetName@eCGuiWindow2@@QBEABVbCString@@XZ"));
    risen.tabelle = export_suchen(game, "??_7gCHudModule2@@6B@");
    risen.system = export_suchen(game, NAME("?GetSystem@gCHudModule2@@SAPEAVgCHudSystem2@@XZ", "?GetSystem@gCHudModule2@@SGPAVgCHudSystem2@@XZ"));
    risen.blaettert = export_suchen(game, NAME("?IsBrowsing@gCHudSystem2@@QEBA_NXZ", "?IsBrowsing@gCHudSystem2@@QBE_NXZ"));
    risen.sichtbar = export_suchen(game, NAME("?IsVisible@gCHudSystem2@@QEBA_NW4gEHudPage@@@Z", "?IsVisible@gCHudSystem2@@QBE_NW4gEHudPage@@@Z"));
    risen.seite = export_suchen(game, NAME("?FindPage@gCHudSystem2@@QEBAPEAVgCHudPage2@@W4gEHudPage@@@Z", "?FindPage@gCHudSystem2@@QBEPAVgCHudPage2@@W4gEHudPage@@@Z"));
    passt = risen.bereit && risen.verwaltung && risen.anzahl && risen.modul && risen.name
         && risen.tabelle && risen.system && risen.blaettert && risen.sichtbar && risen.seite;
    if (passt) risen_meldung = RegisterWindowMessageA("DXWND_ALTERNATIVE_SEITE");
    return passt;
}

static BOOL risen_nachsehen(void)
{
    void *verwaltung, *system, *seite;
    const char *name;
    int i, n;

    if (!JA(((RisenFrage_t)risen.bereit)())) return FALSE;
    verwaltung = ((RisenHolen_t)risen.verwaltung)();
    n = ((RisenZahl_t)risen.anzahl)(FUER(verwaltung));
    for (i = 0; i < n; i++) {
        void **modul = ((RisenNummer_t)risen.modul)(FUER(verwaltung), i);
        if (modul && *modul == risen.tabelle) break;
    }
    if (i >= n) return FALSE;
    system = ((RisenHolen_t)risen.system)();
    if (!system || JA(((RisenSichtbar_t)risen.sichtbar)(FUER(system), SEITE_LADEN))) return FALSE;

    seite = ((RisenNummer_t)risen.seite)(FUER(system), SEITE_SPIEL);
    if (!seite) return FALSE;
    name = *((RisenName_t)risen.name)(FUER(seite));
    n = name ? lstrlenA(name) : 0;
    if (n < 2 || !lstrcmpA(name + n - 2, "_C")) return FALSE;

    if (!JA(((RisenZahl_t)risen.blaettert)(FUER(system)))) return JA(((RisenSichtbar_t)risen.sichtbar)(FUER(system), SEITE_SPIEL));
    if (!JA(((RisenSichtbar_t)risen.sichtbar)(FUER(system), SEITE_GESPRAECH))) return FALSE;
    for (i = SEITE_SPIEL + 1; i < SEITE_LADEN; i++)
        if (i != SEITE_GESPRAECH && JA(((RisenSichtbar_t)risen.sichtbar)(FUER(system), i))) return FALSE;
    return TRUE;
}

static BOOL maus_meldung(UINT meldung)
{
    if (!risen_meldung || meldung != risen_meldung) return FALSE;
    risen_spielt = risen_nachsehen();
    risen_gefragt = FALSE;
    return TRUE;
}

static void maus_halten_eins(void)
{
    static DWORD gefragt_um;
    DWORD jetzt = GetTickCount();

    if (!risen_finden()) return;
    if (z.aktiv && jetzt - gefragt_um >= (risen_gefragt ? 2000 : 50)) {
        gefragt_um = jetzt;
        risen_gefragt = TRUE;
        PostMessageA(z.fenster, risen_meldung, 0, 0);
    }
    im_bild_halten(risen_spielt);
}
