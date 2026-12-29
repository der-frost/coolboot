#define BP_ART(k) ((k)[0x10])
#define BP_GERAET(k) (*(short *)((k) + 0x14))
#define BP_TASTE(k) (*(short *)((k) + 0x16))
#define BP_NAME(k) ((char *)(k) + 0x1C)
#define BP_ZAHL(k) (*(float *)((k) + 0x34))

enum { BP_LT = 1 << 16, BP_RT = 1 << 17, BP_HOCH = 1 << 18, BP_RUNTER = 1 << 19, BP_LINKS = 1 << 20, BP_RECHTS = 1 << 21 };
enum { BP_MAUS, BP_TASTATUR, BP_KEINS };
enum { BP_KNOEPFE = 22, BP_JE_KNOPF = 3 };

typedef struct { short geraet, taste; } BpTaste;

static struct {
    BOOL da;
    BYTE **eingabe_ort, **aktionen_ort;
    DWORD *stand_ort;
    DWORD *mit_controller;
    BYTE ja[0x40];
    DWORD lesen, name;
    DWORD konsole[2], konsole_tabelle[2];
    DWORD knoepfe;
    BpTaste drueckt[BP_KNOEPFE][BP_JE_KNOPF];
    BYTE gesetzt[256];
    BYTE maus;
    int rad;
    DWORD rad_um[2], rad_seit[2];
    BOOL zeiger_zuletzt;
    DWORD kamera_um, kamera_bis;
    BOOL waehlen, legende, davor, weiter, verlassen;
    DWORD karte_bild, karte_auf;
    BYTE *karte;
    int karte_her;
    BOOL karte_liste, karte_legende;
    BOOL karte_zoomt;
    BYTE **toene_ort;
    struct { BYTE *knoten; BYTE art; } knoten[64];
    int anzahl;
} bp;

static const struct { DWORD knopf; const char *spiel[2], *menue[2], *liste; } bp_belegung[] = {
    { 0x1000,   { "UseAction", "ActionMenuOpen" },    { "ZW_SELECT" } },
    { 0x2000,   { "PickupItem", "PickupMenuOpen" } },
    { 0x4000,   { "InventoryMenuOpen" } },
    { 0x8000,   { "DropItem" },                       { "ZW_CANCEL" } },
    { BP_RT,    { "FireWeapon" },                     { "ZW_MWHEELDOWN" } },
    { BP_LT,    { "CrouchSneak" },                    { "ZW_MWHEELUP" } },
    { 0x200,    { "ReloadWeapon" } },
    { 0x100,    { "Map" },                            { "Map" } },
    { 0x40,     { "ThrowItem" } },
    { 0x10,     { "IngameMenu" },                     { "ZW_CANCEL" } },
    { 0x20,     { "Briefing" },                       { "Briefing" } },
    { 1,        { "CameraZoomIn" },                   { "ZW_UP" },                  "MenuUp" },
    { 2,        { "CameraZoomOut" },                  { "ZW_DOWN" },                "MenuDown" },
    { 4,        { "Swap" },                           { "ZW_LEFT" },                "MenuLeft" },
    { 8,        { "CycleInventory" },                 { "ZW_RIGHT" },               "MenuRight" },
    { BP_HOCH,  { NULL },                             { "ZW_UP" } },
    { BP_RUNTER, { NULL },                            { "ZW_DOWN" } },
    { BP_LINKS, { NULL },                             { "ZW_LEFT" } },
    { BP_RECHTS, { NULL },                            { "ZW_RIGHT" } },
};

static BYTE *bp_wurzel(void)
{
    BYTE *aktionen = bp.da ? *bp.aktionen_ort : NULL;
    return aktionen ? aktionen + 4 : NULL;
}

static BYTE *bp_knoten(BYTE *k, const char *name, int tiefe)
{
    BYTE *gefunden = NULL;
    if (!lstrcmpA(BP_NAME(k), name)) return k;
    if (tiefe < 16) for (k = *(BYTE **)(k + 8); k && !gefunden; k = *(BYTE **)(k + 0xC)) gefunden = bp_knoten(k, name, tiefe + 1);
    return gefunden;
}

static int bp_art_von(int geraet)
{
    BYTE *eingabe = *bp.eingabe_ort, *g;
    if (!eingabe || geraet < 0 || geraet >= 32) return BP_KEINS;
    g = *(BYTE **)(eingabe + 0x10 + geraet * 4);
    return g && *(DWORD *)(g + 4) <= BP_TASTATUR ? *(DWORD *)(g + 4) : BP_KEINS;
}

static BOOL bp_ausloeser(BYTE *k, BpTaste *t, int tiefe)
{
    if (!k || tiefe > 16) return FALSE;
    if (BP_ART(k) == 1) return bp_ausloeser(*(BYTE **)(k + 0x3C), t, tiefe + 1);
    if (BP_ART(k) != 2 && BP_TASTE(k) >= 0 && BP_TASTE(k) < 256 && bp_art_von(BP_GERAET(k)) != BP_KEINS) {
        t->geraet = bp_art_von(BP_GERAET(k));
        t->taste = BP_TASTE(k);
        return TRUE;
    }
    for (k = *(BYTE **)(k + 8); k; k = *(BYTE **)(k + 0xC)) if (bp_ausloeser(k, t, tiefe + 1)) return TRUE;
    return FALSE;
}

static BpTaste bp_taste(const char *name)
{
    BpTaste t = { BP_KEINS, 0 };
    BYTE *wurzel = bp_wurzel(), *k = wurzel && name ? bp_knoten(wurzel, name, 0) : NULL;
    if (k && !bp_ausloeser(k, &t, 0)) t.geraet = BP_KEINS;
    return t;
}

static void bp_knoten_stellen(BYTE *k, const char *const *namen, const float *zahlen, int anzahl, int tiefe)
{
    int i;
    for (i = 0; i < anzahl; i++) {
        if (lstrcmpA(BP_NAME(k), namen[i])) continue;
        if (BP_ART(k) != 2) {
            if (bp.anzahl == ANZAHL(bp.knoten)) return;
            bp.knoten[bp.anzahl].knoten = k;
            bp.knoten[bp.anzahl++].art = BP_ART(k);
            BP_ART(k) = 2;
        }
        BP_ZAHL(k) = zahlen[i];
        return;
    }
    if (tiefe < 16) for (k = *(BYTE **)(k + 8); k; k = *(BYTE **)(k + 0xC)) bp_knoten_stellen(k, namen, zahlen, anzahl, tiefe + 1);
}

static BOOL bp_gibt_es(BYTE *k, BYTE *gesucht, int tiefe)
{
    if (k == gesucht) return TRUE;
    if (tiefe < 16) for (k = *(BYTE **)(k + 8); k; k = *(BYTE **)(k + 0xC)) if (bp_gibt_es(k, gesucht, tiefe + 1)) return TRUE;
    return FALSE;
}

static void bp_knoten_zurueck(void)
{
    BYTE *wurzel = bp_wurzel();
    int i;
    for (i = 0; i < bp.anzahl; i++) {
        BYTE *k = bp.knoten[i].knoten;
        if (!wurzel || !bp_gibt_es(wurzel, k, 0) || BP_ART(k) != 2) continue;
        BP_ART(k) = bp.knoten[i].art;
        BP_ZAHL(k) = 0;
    }
    bp.anzahl = 0;
}

static void bp_sticks(const PadStand *s)
{
    static const char *const namen[] = { "Stick1h", "Stick1v", "Stick2h", "Stick2v", "MapCameraRight", "MapCameraDown", "MapMoveUp", "MapMoveDown",
                                         "MapSelect", "MapLegend", "MapPrev", "MapNext", "CancelExit" };
    static DWORD stand;
    BYTE *wurzel = bp_wurzel();
    float zahlen[13];

    if (!wurzel) return;
    if (stand != *bp.stand_ort) bp.anzahl = 0;
    stand = *bp.stand_ort;
    pad_achse(s->lx, s->ly, 7849, &zahlen[0], &zahlen[1]);
    pad_achse(s->rx, s->ry, 8689, &zahlen[2], &zahlen[3]);
    memset(zahlen + 4, 0, 4 * sizeof(float));
    if (bp.karte && !bp.karte_liste) {
        zahlen[4] = zahlen[2];
        zahlen[5] = zahlen[3];
        if (abs(s->lx) > abs(s->ly)) zahlen[4] += zahlen[0];
        else if (zahlen[1] < 0) zahlen[6] = -zahlen[1];
        else zahlen[7] = zahlen[1];
        if (zahlen[4] > 1) zahlen[4] = 1;
        if (zahlen[4] < -1) zahlen[4] = -1;
    }
    bp.karte_zoomt = zahlen[6] != 0 || zahlen[7] != 0;
    zahlen[8] = bp.waehlen ? 1.0f : 0.0f;
    zahlen[9] = bp.legende ? 1.0f : 0.0f;
    zahlen[10] = bp.davor ? 1.0f : 0.0f;
    zahlen[11] = bp.weiter ? 1.0f : 0.0f;
    zahlen[12] = bp.verlassen ? 1.0f : 0.0f;
    bp_knoten_stellen(wurzel, namen, zahlen, ANZAHL(namen), 0);
    bp.mit_controller[1] = (DWORD)bp.ja;
    bp.mit_controller[2] = stand;
}

static BOOL bp_menue_offen(void)
{
    return bm.menue_um && GetTickCount() - bm.menue_um + 1 < 300;
}

static DWORD bp_gedrueckt(const PadStand *s)
{
    static BOOL stick;
    DWORD k = s->knoepfe;
    int x = s->lx, y = s->ly;
    if (s->lt >= 80) k |= BP_LT;
    if (s->rt >= 80) k |= BP_RT;
    stick = pad_weit(s->lx, s->ly, stick ? 12000 : 18000);
    if (stick) k |= abs(x) > abs(y) ? (x < 0 ? BP_LINKS : BP_RECHTS) : (y < 0 ? BP_RUNTER : BP_HOCH);
    return k;
}

static BOOL bp_karte_knopf(int n)
{
    if (n == 15) {
        if (bp.karte_liste) bp.waehlen = TRUE;
        else if (bp.karte_legende) bp.legende = TRUE;
        else bp.drueckt[n][0] = bp_taste("Map");
        return TRUE;
    }
    if (n == 14) { bp.legende = TRUE; return TRUE; }
    if (n == 8 || n == 5) return FALSE;
    if (n == 4) { bp.drueckt[n][0] = bp_taste("Map"); return TRUE; }
    if (bp.karte_liste) return FALSE;
    if (n == 12) bp.waehlen = TRUE;
    if (n == 2) bp.davor = TRUE;
    if (n == 3) bp.weiter = TRUE;
    return TRUE;
}

static void bp_knopf_neu(int n, BOOL menue)
{
    BOOL liste = !menue && !bp.karte && bp.knoepfe & 0x7000 & ~(1u << n);
    int i, j;

    for (j = 0; j < BP_JE_KNOPF; j++) bp.drueckt[n][j].geraet = BP_KEINS;
    for (i = 0; i < ANZAHL(bp_belegung) && bp_belegung[i].knopf != 1u << n; i++);
    if (i == ANZAHL(bp_belegung)) return;
    if (bp.karte) {
        if (bp_karte_knopf(n)) return;
        menue = TRUE;
        bp.zeiger_zuletzt = FALSE;
    }
    if (menue && n == 12) {
        bp.drueckt[n][0] = bp_taste(bp.zeiger_zuletzt ? "ZW_LBUTTON" : "ZW_SELECT");
        return;
    }
    if (!menue && n == 15) bp.verlassen = TRUE;
    if (liste && bp_belegung[i].liste) {
        bp.drueckt[n][0] = bp_taste(bp_belegung[i].liste);
        return;
    }
    if (menue && (n < 4 || n >= 18)) bp.zeiger_zuletzt = FALSE;
    for (j = 0; j < 2; j++) bp.drueckt[n][j] = bp_taste(menue ? bp_belegung[i].menue[j] : bp_belegung[i].spiel[j]);
}

static void bp_kamera(BOOL gedrueckt, BOOL neu)
{
    enum { N = 7 };
    DWORD jetzt = GetTickCount();
    if (neu) bp.kamera_um = jetzt | 1;
    if (gedrueckt) {
        if (bp.kamera_um && jetzt - bp.kamera_um + 1 > 300) {
            bp.kamera_um = 0;
            bp.drueckt[N][0] = bp_taste("CameraZoom");
        }
        return;
    }
    if (bp.kamera_um) {
        bp.kamera_um = 0;
        bp.kamera_bis = (jetzt + 60) | 1;
        bp.drueckt[N][0] = bp_taste("ToggleCamera");
    } else if (!bp.kamera_bis || (int)(jetzt - bp.kamera_bis) >= 0) {
        bp.kamera_bis = 0;
        bp.drueckt[N][0].geraet = BP_KEINS;
    }
}

static void bp_rad_drehen(int richtung, BOOL an)
{
    DWORD jetzt = GetTickCount();
    if (!an) { bp.rad_seit[richtung] = 0; return; }
    if (!bp.rad_seit[richtung]) bp.rad_seit[richtung] = jetzt | 1;
    else if (jetzt - bp.rad_seit[richtung] + 1 < 400 || jetzt - bp.rad_um[richtung] < 120) return;
    bp.rad_um[richtung] = jetzt;
    bp.rad += richtung ? -120 : 120;
}

static void bp_taste_setzen(BYTE *tastatur, int taste, BYTE soll)
{
    BYTE *zustand = *(BYTE **)(tastatur + 0x2C) + taste;
    DWORD *zeiten = *(DWORD **)(tastatur + 0x28) + taste * 4;
    if (*zustand == soll) return;
    memmove(zeiten + 1, zeiten, 12);
    zeiten[0] = *(DWORD *)(tastatur + 0x50);
    *zustand = soll;
}

static void bp_tasten(BYTE *tastatur, DWORD knoepfe)
{
    BYTE soll[256];
    BOOL rad[2] = { FALSE, FALSE };
    int n, j, anzahl = *(int *)(tastatur + 0x30);

    memset(soll, 0, sizeof(soll));
    bp.maus = 0;
    for (n = 0; n < BP_KNOEPFE; n++) {
        if (!(knoepfe & 1u << n) && !(n == 7 && bp.kamera_bis)) continue;
        for (j = 0; j < BP_JE_KNOPF; j++) {
            BpTaste t = bp.drueckt[n][j];
            if (t.geraet == BP_TASTATUR) soll[t.taste] = 1;
            else if (t.geraet == BP_MAUS && t.taste < 8) bp.maus |= 1 << t.taste;
            else if (t.geraet == BP_MAUS && t.taste < 10) rad[t.taste - 8] = TRUE;
        }
    }
    for (n = 0; n < 2; n++) bp_rad_drehen(n, rad[n]);
    for (n = 0; n < 256 && n < anzahl; n++) {
        if (soll[n] != bp.gesetzt[n]) bp_taste_setzen(tastatur, n, soll[n]);
        bp.gesetzt[n] = soll[n];
    }
}

static void bp_mausstand(BYTE *daten, DWORD knoepfe)
{
    DWORD i;
    if (!bp.da) return;
    for (i = 0; i < knoepfe; i++) if (bp.maus & 1 << i) daten[12 + i] |= 0x80;
    ((LONG *)daten)[2] += bp.rad;
    bp.rad = 0;
}

static void bp_umschalten(BOOL an)
{
    pad_an = an;
    cp.maus_kennt = FALSE;
    bp.zeiger_zuletzt = FALSE;
    if (an) return;
    bp_knoten_zurueck();
    bp.mit_controller[2] = *bp.stand_ort - 1;
}

static void bp_schritt(BYTE *tastatur)
{
    static const PadStand nichts;
    BOOL vorn = !park.fenster && im_vordergrund(), benutzt = pad_lesen(), menue = bp_menue_offen();
    const PadStand *s;
    DWORD knoepfe, neu;
    int n;

    if (bp.karte && ++bp.karte_her > 2) bp.karte = NULL;
    if (!vorn) cp.maus_kennt = FALSE;
    else if (!pad_an && benutzt) bp_umschalten(TRUE);
    else if (pad_an && !benutzt && (cp.taste || pad_maus_bewegt())) bp_umschalten(FALSE);
    cp.taste = FALSE;

    s = pad_an && vorn ? &cp.jetzt : &nichts;
    knoepfe = bp_gedrueckt(s);
    neu = knoepfe & ~bp.knoepfe;
    bp.knoepfe = knoepfe;
    bp.waehlen = bp.legende = bp.davor = bp.weiter = bp.verlassen = FALSE;
    for (n = 0; n < BP_KNOEPFE; n++) if (n != 7 && neu & 1u << n) bp_knopf_neu(n, menue);
    if (pad_an && vorn && !bp.karte && !(menue && neu & 0x80)) bp_kamera((knoepfe & 0x80) != 0, (neu & 0x80) != 0);
    else {
        bp.kamera_um = bp.kamera_bis = 0;
        bp.drueckt[7][0].geraet = BP_KEINS;
    }
    bp_tasten(tastatur, knoepfe);
    if (pad_an) bp_sticks(s);
}

static DWORD __attribute__((fastcall)) bp_lesen(BYTE *tastatur, DWORD leer)
{
    DWORD ergebnis = ((PadRuf0_t)bp.lesen)(tastatur, leer);
    if (z.aktiv && *bp.eingabe_ort && *(void **)(tastatur + 0x28) && *(void **)(tastatur + 0x2C)) bp_schritt(tastatur);
    return ergebnis;
}

static DWORD __attribute__((fastcall)) bp_figur(BYTE *steuerung, DWORD leer);
static DWORD __attribute__((fastcall)) bp_seitwaerts(BYTE *steuerung, DWORD leer);

static BYTE *bp_andere_steuerung(BYTE *steuerung, BOOL konsole)
{
    BYTE **alle = *(BYTE ***)(steuerung + 0xC), *neu;
    DWORD *tabelle, *hier = *(DWORD **)steuerung, unsere;
    int i = -1, seit;

    if (!alle || alle[10] != steuerung) return NULL;
    for (seit = 0; seit < 2; seit++) if (steuerung == alle[(konsole ? 12 : 14) - seit]) i = seit;
    if (i < 0 || !(neu = alle[(konsole ? 14 : 12) - i])) return NULL;
    tabelle = *(DWORD **)neu;
    if (konsole && (DWORD)tabelle != bp.konsole_tabelle[i]) {
        if (bp.konsole_tabelle[i] || tabelle[5] != hier[5] || tabelle[6] != hier[6]) return NULL;
        unsere = (DWORD)(i ? bp_seitwaerts : bp_figur);
        bp.konsole[i] = tabelle[0];
        if (!exe_schreiben((BYTE *)tabelle, &unsere, 4)) return NULL;
        bp.konsole_tabelle[i] = (DWORD)tabelle;
    }
    alle[10] = neu;
    return neu;
}

static DWORD bp_konsole(BYTE *steuerung, DWORD leer, int welche)
{
    BYTE *andere = pad_an ? NULL : bp_andere_steuerung(steuerung, FALSE);
    bm.gespielt_um = GetTickCount() | 1;
    return andere ? ((PadRuf0_t)**(DWORD **)andere)(andere, leer) : ((PadRuf0_t)bp.konsole[welche])(steuerung, leer);
}

static DWORD __attribute__((fastcall)) bp_figur(BYTE *steuerung, DWORD leer) { return bp_konsole(steuerung, leer, 0); }
static DWORD __attribute__((fastcall)) bp_seitwaerts(BYTE *steuerung, DWORD leer) { return bp_konsole(steuerung, leer, 1); }

static BOOL bp_zeiger_bewegen(float *ort, const int *gross)
{
    static DWORD zuletzt;
    DWORD jetzt = GetTickCount(), dauer = jetzt - zuletzt;
    float x, y;
    int i;

    zuletzt = jetzt;
    if (park.fenster || !im_vordergrund() || bp.karte) return FALSE;
    pad_achse(cp.jetzt.rx, cp.jetzt.ry, 8689, &x, &y);
    if ((x == 0 && y == 0) || dauer > 200) return FALSE;
    ort[0] += x * gross[1] * dauer / 1100;
    ort[1] += y * gross[1] * dauer / 1100;
    for (i = 0; i < 2; i++) {
        if (ort[i] < 0) ort[i] = 0;
        if (ort[i] > gross[i] - 1) ort[i] = (float)(gross[i] - 1);
    }
    bp.zeiger_zuletzt = TRUE;
    return TRUE;
}

static DWORD __attribute__((fastcall)) bp_karte_bild(BYTE *karte, DWORD leer)
{
    BYTE *sys = *bm.sys_ort, *spiel;
    DWORD ergebnis, *toene = NULL, alt = 0;
    BOOL an = pad_an && sys && !sys[0x7B];

    bp.karte = karte;
    bp.karte_her = 0;
    bp.karte_liste = karte[0x298] != 0;
    bp.karte_legende = karte[0x299] != 0;
    if (an && bp.karte_zoomt && !bp.waehlen && !bp.legende && !bp.davor && !bp.weiter && bp.toene_ort && (spiel = *bp.toene_ort)) toene = *(DWORD **)(spiel + 0xA34);
    if (toene) { alt = *toene; *toene = 0; }
    if (an) sys[0x7B] = 1;
    ergebnis = ((PadRuf0_t)bp.karte_bild)(karte, leer);
    if (toene && !*toene) *toene = alt;
    if (an) sys[0x7B] = 0;
    return ergebnis;
}

static DWORD __attribute__((fastcall)) bp_karte_auf(BYTE *karte, DWORD leer, DWORD a, DWORD zeigen)
{
    BYTE *sys = *bm.sys_ort;
    DWORD ergebnis;
    BOOL an = pad_an && sys && !sys[0x7B];

    if (an) sys[0x7B] = 1;
    ergebnis = ((PadRuf2_t)bp.karte_auf)(karte, leer, a, zeigen);
    if (an) sys[0x7B] = 0;
    return ergebnis;
}

enum { FELD_DECKKRAFT = 0x214 / 4, FELD_STELLEN = 256 };
static struct { BYTE *feld; void **alt; DWORD deckt; BOOL weg; } bp_felder[16];
static struct { void **alt; void *neu[FELD_STELLEN + 1]; } bp_tabellen[4];

static int bp_feld(BYTE *feld)
{
    int i;
    for (i = 0; i < ANZAHL(bp_felder); i++) if (bp_felder[i].feld == feld) return i;
    return -1;
}

static DWORD __attribute__((fastcall)) bp_deckkraft(BYTE *feld, DWORD leer, DWORD wert)
{
    int i = bp_feld(feld);
    if (i < 0) return 0;
    bp_felder[i].deckt = wert;
    return ((PadRuf1_t)bp_felder[i].alt[FELD_DECKKRAFT])(feld, leer, bp_felder[i].weg ? 0 : wert);
}

static void bp_feld_stellen(const BYTE *zurueck, BYTE *hinweis, BOOL weg)
{
    static int naechstes;
    BYTE *feld;
    void **tabelle;
    int i, k;

    if (memcmp(zurueck - 6, "\x6A\x01\x50\xFF\x52\x18\x50\x8D\x4C\x24\x20\xE8", 12) || IsBadReadPtr(hinweis, 0x40)) return;
    feld = *(BYTE **)(hinweis + 0x38);
    if (!feld || IsBadWritePtr(feld, 4)) return;
    tabelle = *(void ***)feld;
    for (k = 0; k < ANZAHL(bp_tabellen) && tabelle != &bp_tabellen[k].neu[1]; k++);
    i = bp_feld(feld);
    if (k == ANZAHL(bp_tabellen)) {
        if (!weg || IsBadReadPtr(tabelle - 1, sizeof(bp_tabellen[0].neu))) return;
        for (k = 0; k < ANZAHL(bp_tabellen) && bp_tabellen[k].alt && bp_tabellen[k].alt != tabelle; k++);
        if (k == ANZAHL(bp_tabellen)) return;
        if (!bp_tabellen[k].alt) {
            memcpy(bp_tabellen[k].neu, tabelle - 1, sizeof(bp_tabellen[k].neu));
            bp_tabellen[k].neu[1 + FELD_DECKKRAFT] = bp_deckkraft;
            bp_tabellen[k].alt = tabelle;
        }
        if (i < 0) i = naechstes++ % ANZAHL(bp_felder);
        bp_felder[i].feld = feld;
        bp_felder[i].alt = tabelle;
        bp_felder[i].deckt = 0x8C;
        *(void ***)feld = &bp_tabellen[k].neu[1];
    }
    if (i < 0) return;
    bp_felder[i].weg = weg;
    bp_deckkraft(feld, 0, bp_felder[i].deckt);
}

static DWORD __attribute__((fastcall)) bp_name(BYTE *aktionen, DWORD leer, const char *name, DWORD lang)
{
    static const struct { const char *aktion; int knopf; } knoepfe[] = {
        { "UseAction", KN_A }, { "ActionMenuFast", KN_A }, { "ActionMenuOpen", KN_A }, { "ActionMenuClose", KN_A }, { "ContainerMenuClose", KN_A },
        { "ZW_SELECT", KN_A }, { "ZW_LBUTTON", KN_A }, { "Enter", KN_A }, { "StatContinue", KN_A }, { "MapSelect", KN_A }, { "Accept", KN_A },
        { "PickupItem", KN_B }, { "PickupFast", KN_B }, { "PickupMenuOpen", KN_B }, { "PickupMenuClose", KN_B },
        { "InventoryMenuOpen", KN_X }, { "InventoryMenuClose", KN_X }, { "Holster", KN_X }, { "ScopeHolster", KN_X }, { "MapLegend", KN_X },
        { "DropItem", KN_Y }, { "DropBody", KN_Y }, { "ZW_CANCEL", KN_Y }, { "Back", KN_Y }, { "CancelExit", KN_Y },
        { "FireWeapon", KN_RT }, { "CrouchSneak", KN_LT }, { "ReloadWeapon", KN_RB }, { "Map", KN_LB },
        { "IngameMenu", KN_START }, { "Briefing", KN_BACK }, { "WeaponStatus", KN_BACK },
        { "ThrowItem", KN_LS }, { "MapMoveUp", KN_LS }, { "MapMoveDown", KN_LS }, { "MoveUp", KN_LS }, { "MoveDown", KN_LS }, { "MoveLeft", KN_LS },
        { "MoveRight", KN_LS }, { "Run", KN_LS },
        { "ToggleCamera", KN_RS }, { "CameraZoom", KN_RS }, { "MapCameraRight", KN_RS }, { "MapCameraDown", KN_RS },
        { "CameraZoomIn", KN_HOCH }, { "ZW_UP", KN_HOCH }, { "MenuUp", KN_HOCH }, { "CameraZoomOut", KN_RUNTER }, { "ZW_DOWN", KN_RUNTER }, { "MenuDown", KN_RUNTER },
        { "Swap", KN_LINKS }, { "ZW_LEFT", KN_LINKS }, { "MenuLeft", KN_LINKS }, { "MapPrev", KN_LINKS },
        { "CycleInventory", KN_RECHTS }, { "ZW_RIGHT", KN_RECHTS }, { "MenuRight", KN_RECHTS }, { "MapNext", KN_RECHTS },
    };
    static const char *const worte[] = { "A", "B", "X", "Y", "LB", "RB", "LT", "RT", "START", "BACK", "LS", "RS", "D-PAD", "D-PAD", "D-PAD", "D-PAD" };
    static char bilder[KN_ALLE][2];
    int i, k;
    BYTE *hinweis;
    __asm__("movl %%edi, %0" : "=m" (hinweis));
    if (pad_an && name) for (i = 0; i < ANZAHL(knoepfe); i++) {
        if (lstrcmpA(name, knoepfe[i].aktion)) continue;
        k = knoepfe[i].knopf;
        bp_feld_stellen(__builtin_return_address(0), hinweis, bb.da);
        if (!bb.da) return (DWORD)worte[k];
        bilder[k][0] = (char)(0x90 + k);
        return (DWORD)bilder[k];
    }
    bp_feld_stellen(__builtin_return_address(0), hinweis, FALSE);
    return ((PadRuf2_t)bp.name)(aktionen, leer, (DWORD)name, lang);
}

static void blood_pad_einbauen(void)
{
    BYTE *lesen, *eingabe, *wahl, *name, *fragen, *bild, *auf, *lesen_ort, *name_ort, *bild_ort, *auf_ort, *ton;
    DWORD neu;
    int i;

    if (bp.da || !bm.zeiger || !bm.figur || !*bm.sys_ort || (*bm.sys_ort)[0x7B]) return;
    lesen = h2_suchen("83 EC 14 53 55 8B E9 8B 45 70 85 C0 56 57 C7 44 24 14 00 01 00 00 0F 84");
    eingabe = h2_suchen("A1 ? ? ? ? 83 EC 58 56 33 F6 3B C6 57 8B F9 75");
    wahl = h2_suchen("56 8B F1 B9 ? ? ? ? E8 ? ? ? ? 84 C0 74 08 8B 46 38 89 46 28 EB 06 8B 4E 30");
    name = h2_suchen("8B 44 24 04 50 8D 51 04 52 E8 ? ? ? ? 85 C0 75 08 B8 ? ? ? ? C2 08 00 8B 4C 24 08 51 8B C8 E8");
    fragen = h2_suchen("51 56 57 8B F9 8B 0D ? ? ? ? 85 C9 74 34 A1 ? ? ? ? 3B 47 08 74 1E 8B 17");
    bild = h2_suchen("83 EC 1C 56 8B F1 8D 8E A8 00 00 00 E8 ? ? ? ? 84 C0 74 20 8B CE E8 ? ? ? ? 8B 06 8B CE FF 90 90 00 00 00");
    auf = h2_suchen("8A 44 24 08 83 EC 1C 53 55 56 33 DB 3A C3 57 8B F1 0F 84 ? ? ? ? 8B 06 FF 90 90 00 00 00 8B 10 68 10 01 00 00");
    if (!lesen || !eingabe || !wahl || !name || !fragen || !bild || !auf) return;
    lesen_ort = h2_zahl_suchen((DWORD)lesen);
    name_ort = h2_zahl_suchen((DWORD)name);
    bild_ort = h2_zahl_suchen((DWORD)bild);
    auf_ort = h2_zahl_suchen((DWORD)auf);
    bp.eingabe_ort = *(BYTE ***)(eingabe + 1);
    bp.aktionen_ort = *(BYTE ***)(fragen + 7);
    bp.stand_ort = *(DWORD **)(fragen + 16);
    bp.mit_controller = *(DWORD **)(wahl + 4);
    if (!lesen_ort || !name_ort || !bild_ort || !auf_ort || IsBadReadPtr(bp.eingabe_ort, 4) || IsBadReadPtr(bp.aktionen_ort, 4) || IsBadReadPtr(bp.stand_ort, 4)
        || IsBadReadPtr(bp.mit_controller, 12) || IsBadReadPtr((void *)bp.mit_controller[0], 18)
        || lstrcmpA((char *)bp.mit_controller[0], "UseGameController")) return;

    for (i = 0; i < BP_KNOEPFE * BP_JE_KNOPF; i++) bp.drueckt[0][i].geraet = BP_KEINS;
    memset(bp.ja, 0, sizeof(bp.ja));
    BP_ART(bp.ja) = 2;
    BP_GERAET(bp.ja) = BP_TASTE(bp.ja) = -1;
    BP_ZAHL(bp.ja) = 1;
    bp.lesen = (DWORD)lesen;
    bp.name = (DWORD)name;
    bp.karte_bild = (DWORD)bild;
    bp.karte_auf = (DWORD)auf;
    ton = h2_suchen("DF E0 F6 C4 44 0F 8B ? ? ? ? 8B 15 ? ? ? ? 8B 8A 34 0A 00 00 6A 06 E8");
    bp.toene_ort = ton && !IsBadReadPtr(*(void **)(ton + 13), 4) ? *(BYTE ***)(ton + 13) : NULL;
    neu = (DWORD)bp_name;
    if (!exe_schreiben(name_ort, &neu, 4)) return;
    neu = (DWORD)bp_karte_bild;
    if (!exe_schreiben(bild_ort, &neu, 4)) return;
    neu = (DWORD)bp_karte_auf;
    if (!exe_schreiben(auf_ort, &neu, 4)) return;
    neu = (DWORD)bp_lesen;
    bp.da = exe_schreiben(lesen_ort, &neu, 4);
    if (bp.da && KNOPFBILDER) bb_einbauen();
}
