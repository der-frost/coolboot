typedef struct { USHORT seite, art; DWORD angaben; HWND ziel; } Eingabegeraet;

#define ROH_MAUS 2
#define ROH_TASTATUR 6
#define KUERZEL_GESPERRT 0x200
#define MAUS_ALLEIN 0x230

static BOOL sperre_tastatur, sperre_maus;

static UINT eingabe_lesen(Eingabegeraet *g, UINT platz)
{
    typedef UINT (WINAPI *Lesen)(Eingabegeraet *, UINT *, UINT);
    static Lesen lesen;
    UINT anzahl;
    if (!lesen) lesen = (Lesen)echte_adresse("user32.dll", "GetRegisteredRawInputDevices");
    if (!lesen) return 0;
    anzahl = lesen(g, &platz, sizeof(*g));
    return anzahl == (UINT)-1 ? 0 : anzahl;
}

static BOOL maus_angemeldet(void)
{
    Eingabegeraet g[32];
    UINT anzahl = eingabe_lesen(g, ANZAHL(g)), i;
    for (i = 0; i < anzahl; i++) if (g[i].seite == 1 && g[i].art == ROH_MAUS) return TRUE;
    return FALSE;
}

static void eingabe_freigeben(void)
{
    typedef BOOL (WINAPI *Anmelden)(const Eingabegeraet *, UINT, UINT);
    static Anmelden anmelden;
    Eingabegeraet g[32];
    UINT anzahl = eingabe_lesen(g, ANZAHL(g)), i;

    if (!anmelden) anmelden = (Anmelden)echte_adresse("user32.dll", "RegisterRawInputDevices");
    for (i = 0; anmelden && i < anzahl; i++) {
        DWORD weg = 0;
        if (g[i].seite == 1 && (g[i].art == ROH_TASTATUR || g[i].art == 7)) weg = g[i].angaben & KUERZEL_GESPERRT;
        if (g[i].seite == 1 && g[i].art == ROH_MAUS) weg = g[i].angaben & MAUS_ALLEIN;
        if (!weg) continue;
        if (g[i].art == ROH_MAUS) sperre_maus = TRUE;
        else sperre_tastatur = TRUE;
        g[i].angaben &= ~weg;
        anmelden(&g[i], 1, sizeof(g[0]));
    }
}
