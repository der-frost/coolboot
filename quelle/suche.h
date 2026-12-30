#include "wmi_klein.h"

#define WMI_FEHLT ((HRESULT)0x8004100C)
#define WMI_UNBEKANNT ((HRESULT)0x80041002)

static HRESULT WINAPI neu_CoCreateInstance(const GUID *klasse, void *aussen, DWORD wo, const GUID *art, void **ergebnis);
static HRESULT WINAPI neu_CoSetProxyBlanket(void *objekt, DWORD a, DWORD b, WCHAR *c, DWORD d, DWORD e, void *f, DWORD g);

static Ersatz suche_ersatz[] = {
    { "ole32.dll", "CoCreateInstance", neu_CoCreateInstance },
    { "ole32.dll", "CoSetProxyBlanket", neu_CoSetProxyBlanket },
};
#define CO_ANLEGEN ((CoAnlegen_t)suche_ersatz[0].alt)
#define CO_RECHTE ((CoRechte_t)suche_ersatz[1].alt)

typedef struct { void **tabelle; WCHAR name[260]; } SucheGeraet;
typedef struct { void **tabelle; LONG zaehler; int stelle; } SucheListe;
static struct { void **tabelle; } suche_tuer, suche_dienst;
static SucheGeraet suche_geraete[16];
static int suche_anzahl;

static struct { ComText_t text; ComTextWeg_t text_weg; ComWertWeg_t wert_weg; } ole;

static BOOL enthaelt(const WCHAR *text, const WCHAR *teil)
{
    size_t n = wcslen(teil);
    for (; text && *text; text++) if (!_wcsnicmp(text, teil, n)) return TRUE;
    return FALSE;
}

static void com_weg(void *objekt)
{
    ((ComWeg_t)METHODE(objekt, COM_Release))(objekt);
}

static void *echter_dienst(HRESULT *hr)
{
    void *tuer = NULL, *dienst = NULL;
    WCHAR *ort;

    *hr = CO_ANLEGEN(&wmi_klasse, NULL, 1 , &wmi_tuer, &tuer);
    if (FAILED(*hr)) return NULL;
    ort = ole.text(L"\\\\.\\root\\cimv2");
    *hr = ((WmiVerbinden_t)METHODE(tuer, WMI_ConnectServer))(tuer, ort, NULL, NULL, NULL, 0, NULL, NULL, &dienst);
    ole.text_weg(ort);
    com_weg(tuer);
    if (FAILED(*hr)) return NULL;
    CO_RECHTE(dienst, 10, 0, NULL, 3, 3, NULL, 0);
    return dienst;
}

static BOOL liste_lesen(void *liste)
{
    void *g[20];
    ULONG n, i;
    HRESULT hr;

    suche_anzahl = 0;
    for (;;) {
        n = 0;
        hr = ((WmiWeiter_t)METHODE(liste, WMI_Next))(liste, 10000, 20, g, &n);
        if (FAILED(hr)) return FALSE;
        if (!n) return hr <= 1;
        for (i = 0; i < n; i++) {
            ComWert w = { 0 };
            if (SUCCEEDED(((WmiWert_t)METHODE(g[i], WMI_Get))(g[i], L"DeviceID", 0, &w, NULL, NULL)) && w.art == COM_TEXT && w.text
                && wcsstr(w.text, L"IG_") && wcslen(w.text) < ANZAHL(suche_geraete[0].name) && suche_anzahl < ANZAHL(suche_geraete))
                wcscpy(suche_geraete[suche_anzahl++].name, w.text);
            ole.wert_weg(&w);
            com_weg(g[i]);
        }
    }
}

static DWORD geraete_stand(void)
{
    typedef UINT (WINAPI *Auflisten_t)(RAWINPUTDEVICELIST *, UINT *, UINT);
    static Auflisten_t auflisten;
    RAWINPUTDEVICELIST liste[128];
    UINT n = ANZAHL(liste), i;
    DWORD stand = 0;

    if (!auflisten) auflisten = (Auflisten_t)GetProcAddress(GetModuleHandleA("user32.dll"), "GetRawInputDeviceList");
    if (!auflisten) return 0;
    n = auflisten(liste, &n, sizeof(liste[0]));
    if (n == (UINT)-1) return 0;
    for (i = 0; i < n; i++) stand += ((DWORD)liste[i].hDevice ^ liste[i].dwType << 28) * 31 + 1;
    return stand;
}

static struct { BOOL gueltig; DWORD stand, geaendert_um, gefragt_um; } suche;

static BOOL noch_gut(DWORD stand)
{
    DWORD jetzt = GetTickCount();
    if (!suche.gueltig || stand != suche.stand) {
        suche.geaendert_um = jetzt;
        return FALSE;
    }
    return jetzt - suche.geaendert_um > 10000 || jetzt - suche.gefragt_um < 2000;
}

static HRESULT WINAPI stell_art(void *o, const GUID *art, void **ergebnis)
{
    if (ergebnis) *ergebnis = NULL;
    return E_NOINTERFACE;
}

static ULONG WINAPI stell_bleibt(void *o) { return 1; }

#define NICHT(anzahl, angaben) static HRESULT WINAPI stell_nicht_##anzahl angaben { return WMI_FEHLT; }
NICHT(1, (void *a))
NICHT(2, (void *a, void *b))
NICHT(3, (void *a, void *b, void *c))
NICHT(5, (void *a, void *b, void *c, void *d, void *e))
NICHT(6, (void *a, void *b, void *c, void *d, void *e, void *f))
NICHT(7, (void *a, void *b, void *c, void *d, void *e, void *f, void *g))
NICHT(8, (void *a, void *b, void *c, void *d, void *e, void *f, void *g, void *h))

static void **tabelle_anlegen(void **tabelle, const char *angaben)
{
    void *nicht[9];
    int i;

    memset(nicht, 0, sizeof(nicht));
    nicht[1] = stell_nicht_1; nicht[2] = stell_nicht_2; nicht[3] = stell_nicht_3; nicht[5] = stell_nicht_5;
    nicht[6] = stell_nicht_6; nicht[7] = stell_nicht_7; nicht[8] = stell_nicht_8;
    tabelle[0] = stell_art;
    tabelle[1] = tabelle[2] = stell_bleibt;
    for (i = 0; angaben[i]; i++) tabelle[3 + i] = nicht[angaben[i] - '0'];
    return tabelle;
}

static HRESULT WINAPI geraet_wert(void *g, const WCHAR *name, LONG f, ComWert *wert, LONG *art, LONG *herkunft)
{
    if (_wcsicmp(name, L"DeviceID") && _wcsicmp(name, L"PNPDeviceID")) return WMI_UNBEKANNT;
    if (wert) {
        memset(wert, 0, sizeof(*wert));
        wert->art = COM_TEXT;
        wert->text = ole.text(((SucheGeraet *)g)->name);
    }
    if (art) *art = COM_TEXT;
    if (herkunft) *herkunft = 0;
    return S_OK;
}

static ULONG WINAPI liste_mehr(void *l) { return InterlockedIncrement(&((SucheListe *)l)->zaehler); }

static ULONG WINAPI liste_weg(void *l)
{
    LONG uebrig = InterlockedDecrement(&((SucheListe *)l)->zaehler);
    if (!uebrig) HeapFree(GetProcessHeap(), 0, l);
    return uebrig;
}

static HRESULT WINAPI liste_anfang(void *l)
{
    ((SucheListe *)l)->stelle = 0;
    return S_OK;
}

static HRESULT WINAPI liste_weiter(void *l, LONG frist, ULONG anzahl, void **geraete, ULONG *bekommen)
{
    SucheListe *liste = l;
    ULONG n = 0;

    while (n < anzahl && liste->stelle < suche_anzahl) geraete[n++] = &suche_geraete[liste->stelle++];
    if (bekommen) *bekommen = n;
    return n < anzahl ? 1 : S_OK;
}

static HRESULT liste_anlegen(void **ergebnis)
{
    static void *tabelle[8];
    SucheListe *l = HeapAlloc(GetProcessHeap(), 0, sizeof(*l));

    if (!l) return E_OUTOFMEMORY;
    if (!tabelle[0]) {
        tabelle_anlegen(tabelle, "15323");
        tabelle[1] = liste_mehr;
        tabelle[2] = liste_weg;
        tabelle[3] = liste_anfang;
        tabelle[WMI_Next] = liste_weiter;
    }
    l->tabelle = tabelle;
    l->zaehler = 1;
    l->stelle = 0;
    *ergebnis = l;
    return S_OK;
}

static HRESULT fragen(BOOL alle, WCHAR *sprache, WCHAR *text, LONG f, void *umgebung, void **ergebnis)
{
    BOOL geraete = enthaelt(text, L"Win32_PnPEntity");
    DWORD stand = geraete ? geraete_stand() : 0;
    void *dienst, *liste = NULL;
    HRESULT hr;

    if (!ergebnis) return E_POINTER;
    if (geraete && noch_gut(stand)) return liste_anlegen(ergebnis);
    dienst = echter_dienst(&hr);
    if (!dienst) return hr;
    if (alle) hr = ((WmiAlle_t)METHODE(dienst, WMI_CreateInstanceEnum))(dienst, text, f, umgebung, &liste);
    else hr = ((WmiFrage_t)METHODE(dienst, WMI_ExecQuery))(dienst, sprache, text, f, umgebung, &liste);
    com_weg(dienst);
    if (FAILED(hr) || !liste) return hr;
    if (!geraete) {
        *ergebnis = liste;
        return hr;
    }
    suche.gueltig = liste_lesen(liste);
    com_weg(liste);
    suche.stand = stand;
    suche.gefragt_um = GetTickCount();
    return liste_anlegen(ergebnis);
}

static HRESULT WINAPI dienst_alle(void *d, WCHAR *klasse, LONG f, void *umgebung, void **ergebnis)
{
    return fragen(TRUE, NULL, klasse, f, umgebung, ergebnis);
}

static HRESULT WINAPI dienst_frage(void *d, WCHAR *sprache, WCHAR *frage, LONG f, void *umgebung, void **ergebnis)
{
    return fragen(FALSE, sprache, frage, f, umgebung, ergebnis);
}

static HRESULT WINAPI tuer_verbinden(void *t, WCHAR *ort, WCHAR *wer, WCHAR *wort, WCHAR *land, LONG f, WCHAR *stelle, void *umgebung, void **dienst)
{
    void *echt = NULL;
    HRESULT hr;

    if (enthaelt(ort, L"cimv2")) {
        *dienst = &suche_dienst;
        return S_OK;
    }
    hr = CO_ANLEGEN(&wmi_klasse, NULL, 1, &wmi_tuer, &echt);
    if (FAILED(hr)) return hr;
    hr = ((WmiVerbinden_t)METHODE(echt, WMI_ConnectServer))(echt, ort, wer, wort, land, f, stelle, umgebung, dienst);
    com_weg(echt);
    return hr;
}

static BOOL suche_bereit(void)
{
    static void *tuer[4], *dienst[26], *geraet[27];
    HMODULE dll;
    int i;

    if (suche_tuer.tabelle) return TRUE;
    dll = LoadLibraryA("oleaut32.dll");
    ole.text = (ComText_t)GetProcAddress(dll, "SysAllocString");
    ole.text_weg = (ComTextWeg_t)GetProcAddress(dll, "SysFreeString");
    ole.wert_weg = (ComWertWeg_t)GetProcAddress(dll, "VariantClear");
    if (!ole.text || !ole.text_weg || !ole.wert_weg) return FALSE;

    tabelle_anlegen(geraet, "265252613233333255225133");
    geraet[WMI_Get] = geraet_wert;
    for (i = 0; i < ANZAHL(suche_geraete); i++) suche_geraete[i].tabelle = geraet;
    suche_dienst.tabelle = tabelle_anlegen(dienst, "6236" "5555555555555" "6666" "87");
    dienst[WMI_CreateInstanceEnum] = dienst_alle;
    dienst[WMI_ExecQuery] = dienst_frage;
    tabelle_anlegen(tuer, "");
    tuer[WMI_ConnectServer] = tuer_verbinden;
    suche_tuer.tabelle = tuer;
    return TRUE;
}

static HRESULT WINAPI neu_CoCreateInstance(const GUID *klasse, void *aussen, DWORD wo, const GUID *art, void **ergebnis)
{
    if (!memcmp(klasse, &wmi_klasse, sizeof(GUID)) && !memcmp(art, &wmi_tuer, sizeof(GUID)) && ergebnis && suche_bereit()) {
        *ergebnis = &suche_tuer;
        return S_OK;
    }
    return CO_ANLEGEN(klasse, aussen, wo, art, ergebnis);
}

static HRESULT WINAPI neu_CoSetProxyBlanket(void *objekt, DWORD a, DWORD b, WCHAR *c, DWORD d, DWORD e, void *f, DWORD g)
{
    return objekt == &suche_dienst ? S_OK : CO_RECHTE(objekt, a, b, c, d, e, f, g);
}

#if defined(SPIEL_LEGO) || defined(SPIEL_LEGOBATMAN)
static void suche_umbiegen(void)
{
    if (!GetModuleHandleA("ole32.dll") || !spiel_ist_in(spiele_mit_langer_suche, ANZAHL(spiele_mit_langer_suche))) return;
    originale_suchen(suche_ersatz, ANZAHL(suche_ersatz));
    if (suche_ersatz[0].alt && suche_ersatz[1].alt) exe_zeiger_tauschen(suche_ersatz, ANZAHL(suche_ersatz));
}
#endif
