#define H2_SYS (*h2.sys_ort)
#define H2_CONTROLLER (H2_SYS[0x60])
#define H2_ZAEHLER ((float *)(H2_SYS + 0x7E4))
#define H2_AKTIONEN (*(BYTE **)(H2_SYS + 0x1704))
#define H2_UHR (*(BYTE **)(H2_SYS + 0x170C))
#define H2_EINSTELLUNGEN (*(BYTE **)(H2_SYS + 0x194C))

enum { H2_ANWENDEN = 0, H2_EINTRAGEN = 1, H2_AKTIV = 11, H2_NUMMER = 17, H2_LESEN = 9 };
enum { H2_METHODEN = 64 };

static struct {
    BOOL gesucht, geht_nicht, da, erstes_mal_vorbei;
    BOOL figur_da;
    BYTE *zeiger;
    BOOL uhr_da;
    DWORD gespielt_um;
    BYTE *fuer;
    BOOL je_pad;
    BYTE **sys_ort, **eingabe_ort, **speicher_ort;
    BYTE *geraet_neu, *steuerung, *schritt;
    DWORD maus_tabelle, pad_tabelle;
    DWORD eingabe_tabelle[1 + H2_METHODEN], aktionen_tabelle[1 + H2_METHODEN], geraet_tabelle[12];
    DWORD alt_lesen, alt_anwenden, alt_aktiv, eintragen;
    DWORD *geraet_alt;
    DWORD karte, infos;
    DWORD bild, infos_bild;
    DWORD zurueck_um;
    BOOL figur_pad;
    float maus[2];
    DWORD maus_um;
} h2;
#define H2_UHR_DA h2.uhr_da

enum { H2_ANTIPPEN = 4, H2_FESTHALTEN = 6, H2_KLICKHALTEN = 7 };
enum {
    LINKS_HOCH = 0x20000, LINKS_RUNTER, LINKS_LINKS, LINKS_RECHTS, RECHTS_HOCH, RECHTS_RUNTER, RECHTS_LINKS, RECHTS_RECHTS,
    P_Y, P_B, P_A, P_X, P_LT, P_RT, P_LB, P_RB, P_ZURUECK, P_L3, P_R3, P_START, P_HOCH, P_RECHTS, P_RUNTER, P_LINKS,
    M_LINKS = 0x10000, M_RECHTS, M_RAD_HOCH = 0x10005, M_RAD_RUNTER,
    OHNE = -1
};

static const struct { const char *was; int wann, knopf, wann_taste, taste; const char *nicht_knopf, *nicht_taste; } h2_belegung[] = {
    { "MoveUp",                HALTEN,         LINKS_HOCH,    HALTEN,         0x11 },
    { "MoveDown",              HALTEN,         LINKS_RUNTER,  HALTEN,         0x1F },
    { "MoveLeft",              HALTEN,         LINKS_LINKS,   HALTEN,         0x1E },
    { "MoveRight",             HALTEN,         LINKS_RECHTS,  HALTEN,         0x20 },
    { "TurnLeft",              HALTEN,         RECHTS_LINKS,  NIE,            OHNE },
    { "TurnRight",             HALTEN,         RECHTS_RECHTS, NIE,            OHNE },
    { "CameraLeft",            HALTEN,         RECHTS_LINKS,  NIE,            OHNE },
    { "CameraRight",           HALTEN,         RECHTS_RECHTS, NIE,            OHNE },
    { "CameraUp",              HALTEN,         RECHTS_HOCH,   NIE,            OHNE },
    { "CameraDown",            HALTEN,         RECHTS_RUNTER, NIE,            OHNE },
    { "LeanOutLeft",           HALTEN,         P_LINKS,       HALTEN,         0x2C , "LeanOutLeftShoot", "LeanOutLeftShoot" },
    { "LeanOutRight",          HALTEN,         P_RECHTS,      HALTEN,         0x2E , "LeanOutRightShoot", "LeanOutRightShoot" },
    { "LeanOutLeftShoot",      H2_KLICKHALTEN, P_LINKS,       H2_KLICKHALTEN, 0x2C },
    { "LeanOutRightShoot",     H2_KLICKHALTEN, P_RECHTS,      H2_KLICKHALTEN, 0x2E },
    { "CameraDistanceZoomIn",  TIPPEN,         P_HOCH,        TIPPEN,         M_RAD_HOCH },
    { "CameraDistanceZoomOut", TIPPEN,         P_RUNTER,      TIPPEN,         M_RAD_RUNTER },
    { "DoAction",              TIPPEN,         P_A,           TIPPEN,         0x12 },
    { "AS_OpenSelection",      HALTEN,         P_A,           HALTEN,         0x12 },
    { "CloseKHole",            HALTEN,         P_A,           HALTEN,         0x12 },
    { "FireWeapon",            HALTEN,         P_RT,          HALTEN,         M_LINKS },
    { "ReloadWeapon",          TIPPEN,         P_RB,          TIPPEN,         0x13 },
    { "Reload",                TIPPEN,         P_RB,          TIPPEN,         0x13 },
    { "DropItem",              TIPPEN,         P_B,           LOSLASSEN,      0x22 },
    { "DropBody",              TIPPEN,         P_B,           TIPPEN,         M_RECHTS },
    { "Sneak",                 H2_ANTIPPEN,    P_LB,          TIPPEN,         0x39 },
    { "Crouch",                H2_FESTHALTEN,  P_LB,          HALTEN,         0x1D , "Sneak", NULL },
    { "Run",                   H2_FESTHALTEN,  P_LT,          HALTEN,         0x2A },
    { "RunToggle",             H2_ANTIPPEN,    P_LT,          TIPPEN,         0x3A },
    { "ToggleCamera",          TIPPEN,         P_R3,          TIPPEN,         0x3B },
    { "CameraResetPos",        NIE,            OHNE,          NIE,            OHNE },
    { "AimSpeed",              H2_FESTHALTEN,  P_L3,          NIE,            OHNE },
    { "QI_OpenQuickInv",       HALTEN,         P_X,           HALTEN,         0x10 },
    { "SelectForward",         TIPPEN,         P_HOCH,        TIPPEN,         0x11 },
    { "SelectBackward",        TIPPEN,         P_RUNTER,      TIPPEN,         0x1F },
    { "SelectRight",           TIPPEN,         P_RECHTS,      TIPPEN,         0x20 },
    { "SelectLeft",            TIPPEN,         P_LINKS,       TIPPEN,         0x1E },
    { "IS_OpenSelection",      TIPPEN,         P_Y,           TIPPEN,         M_RECHTS, NULL, "FireWeapon" },
    { "IS_CloseSelection",     TIPPEN,         P_Y,           TIPPEN,         M_RECHTS },
    { "IS_DropItem",           TIPPEN,         P_B,           LOSLASSEN,      0x22 },
    { "IS_Equip",              LOSLASSEN,      P_A,           LOSLASSEN,      M_LINKS },
    { "IS_Right",              TIPPEN,         P_RECHTS,      TIPPEN,         0xCD },
    { "IS_Left",               TIPPEN,         P_LINKS,       TIPPEN,         0xCB },
    { "IS_KeyArrowUp",         TIPPEN,         P_HOCH,        TIPPEN,         0xC8 },
    { "IS_KeyArrowDown",       TIPPEN,         P_RUNTER,      TIPPEN,         0xD0 },
    { "KeyArrowUp",            TIPPEN,         P_HOCH,        TIPPEN,         0xC8 },
    { "KeyArrowDown",          TIPPEN,         P_RUNTER,      TIPPEN,         0xD0 },
    { "Triangle",              TIPPEN,         P_Y,           TIPPEN,         0x14 },
    { "SniperZoomIn",          TIPPEN,         P_HOCH,        TIPPEN,         M_RAD_HOCH },
    { "SniperZoomOut",         TIPPEN,         P_RUNTER,      TIPPEN,         M_RAD_RUNTER },
    { "BinocularsZoomIn",      HALTEN,         P_HOCH,        TIPPEN,         M_RAD_HOCH },
    { "BinocularsZoomOut",     HALTEN,         P_RUNTER,      TIPPEN,         M_RAD_RUNTER },
    { "ScopeExit",             TIPPEN,         P_Y,           LOSLASSEN,      M_RECHTS },
    { "Map",                   LOSLASSEN,      P_ZURUECK,     TIPPEN,         0x32 },
    { "OverrideMap",           HALTEN,         P_ZURUECK,     HALTEN,         0x32 },
    { "MapCameraLeft",         HALTEN,         RECHTS_LINKS,  NIE,            OHNE },
    { "MapCameraRight",        HALTEN,         RECHTS_RECHTS, NIE,            OHNE },
    { "MapCameraUp",           HALTEN,         RECHTS_HOCH,   NIE,            OHNE },
    { "MapCameraDown",         HALTEN,         RECHTS_RUNTER, NIE,            OHNE },
    { "MapMoveUp",             HALTEN,         LINKS_HOCH,    HALTEN,         0x11 },
    { "MapMoveDown",           HALTEN,         LINKS_RUNTER,  HALTEN,         0x1F },
    { "MapLegend",             TIPPEN,         P_X,           NIE,            OHNE },
    { "MapSelect",             TIPPEN,         P_A,           NIE,            OHNE },
    { "Menu",                  TIPPEN,         P_START,       TIPPEN,         0x01 },
    { "Briefing",              HALTEN,         P_ZURUECK,     TIPPEN,         0x30 },
    { "ZW_UP",                 HALTEN,         P_HOCH,        HALTEN,         0xC8 },
    { "ZW_DOWN",               HALTEN,         P_RUNTER,      HALTEN,         0xD0 },
    { "ZW_LEFT",               HALTEN,         P_LINKS,       HALTEN,         0xCB },
    { "ZW_RIGHT",              HALTEN,         P_RECHTS,      HALTEN,         0xCD },
    { "ZW_SELECT",             HALTEN,         P_A,           HALTEN,         0x1C },
    { "ZW_CANCEL",             HALTEN,         P_Y,           TIPPEN,         0x01 },
    { "StartButton",           LOSLASSEN,      P_START,       LOSLASSEN,      0x01 },
    { "DropCutSequence",       LOSLASSEN,      P_Y,           HALTEN,         0x01 },
    { "DropCutSequence2",      LOSLASSEN,      P_A,           HALTEN,         0x01 },
    { "DropCutSequence3",      LOSLASSEN,      P_START,       HALTEN,         0x01 },
    { "ScrollUp",              TIPPEN,         P_RUNTER,      TIPPEN,         M_RAD_RUNTER },
    { "ScrollDown",            TIPPEN,         P_HOCH,        TIPPEN,         M_RAD_HOCH },
    { "PhotoCancel1",          TIPPEN,         P_Y,           TIPPEN,         0x01 },
    { "PhotoCancel2",          TIPPEN,         P_A,           TIPPEN,         M_LINKS },
    { "OSDCancel",             TIPPEN,         P_Y,           TIPPEN,         0x01 },
};

#pragma pack(push, 1)
typedef struct {
    const char *name;
    char platz[0x7C];
    DWORD tasten[4], auch[4];
    BYTE leer1;
    DWORD wann;
    BYTE leer2[2];
    const char *nur, *nicht;
    DWORD leer3;
} H2Eintrag;
#pragma pack(pop)

static void h2_eintragen(BYTE *aktionen, BOOL knoepfe)
{
    PadRuf1_t eintragen = (PadRuf1_t)h2.eintragen;
    H2Eintrag e;
    int i;
    for (i = 0; i < ANZAHL(h2_belegung); i++) {
        memset(&e, 0, sizeof(e));
        memset(e.tasten, 0xFF, sizeof(e.tasten) + sizeof(e.auch));
        strcpy(e.platz, h2_belegung[i].was);
        e.name = e.platz;
        e.tasten[0] = knoepfe ? h2_belegung[i].knopf : h2_belegung[i].taste;
        e.wann = knoepfe ? h2_belegung[i].wann : h2_belegung[i].wann_taste;
        e.nicht = knoepfe ? h2_belegung[i].nicht_knopf : h2_belegung[i].nicht_taste;
        eintragen(aktionen, 0, (DWORD)&e);
    }
}

static DWORD __attribute__((fastcall)) h2_geraet_weg(BYTE *g, DWORD leer, DWORD a)
{
    if (g == cp.geraet) cp.geraet = NULL;
    *(DWORD **)g = h2.geraet_alt;
    return ((PadRuf1_t)h2.geraet_alt[0])(g, leer, a);
}

static BOOL h2_anmelden(BYTE *eingabe)
{
    BYTE *speicher = *h2.speicher_ort, *g, *vorbild = *(BYTE **)(eingabe + 8), *liste;

    if (cp.geraet) return TRUE;
    if (!speicher || !vorbild || !*(void **)(eingabe + 4)) return FALSE;
    g = (BYTE *)((PadRuf1_t)METHODE(speicher, 1))(speicher, 0, 0xCA);
    liste = (BYTE *)((PadRuf1_t)METHODE(speicher, 1))(speicher, 0, 0x1C);
    if (!g || !liste) return FALSE;
    ((PadRuf4_t)h2.geraet_neu)(g, 0, 0x636F6C64, 0x626F6F74, 0x70616431, 0x2);
    h2.geraet_alt = *(DWORD **)g;
    memcpy(h2.geraet_tabelle, h2.geraet_alt, sizeof(h2.geraet_tabelle));
    h2.geraet_tabelle[0] = (DWORD)h2_geraet_weg;
    h2.geraet_tabelle[1] = (DWORD)pad_geraet_nichts1;
    h2.geraet_tabelle[2] = h2.geraet_tabelle[3] = h2.geraet_tabelle[4] = (DWORD)pad_geraet_nichts0;
    h2.geraet_tabelle[5] = (DWORD)pad_geraet_lesen;
    h2.geraet_tabelle[7] = (DWORD)pad_geraet_nichts2;
    *(DWORD **)g = h2.geraet_tabelle;
    pad_geraet_lesen(g, 0);

    memset(liste, 0, 0x1C);
    *(DWORD *)liste = *(DWORD *)vorbild;
    *(DWORD *)(liste + 0x0C) = *(DWORD *)(liste + 0x10) = 2;
    *(DWORD *)(liste + 0x18) = 1;
    ((PadRuf1_t)METHODE(liste, 1))(liste, 0, (DWORD)g);
    ((PadRuf1_t)METHODE(*(void **)(eingabe + 4), 1))(*(void **)(eingabe + 4), 0, (DWORD)g);
    *(void **)(eingabe + 0x10) = liste;
    *(DWORD *)(eingabe + 0x20) = 0;
    *(DWORD *)(eingabe + 0x24) &= ~1;
    cp.geraet = g;
    return TRUE;
}

static void h2_umschalten(BYTE *aktionen, BOOL an)
{
    BYTE *einstellungen = H2_EINSTELLUNGEN;
    pad_an = an;
    if (an) h2.je_pad = TRUE;
    H2_CONTROLLER = an;
    cp.maus_kennt = FALSE;
    einstellungen[0xF8] = !an;
    h2_eintragen(aktionen, an);
    if (!an) ((PadRuf1_t)h2.alt_anwenden)(aktionen, 0, (DWORD)(einstellungen + 0x84));
}

static void h2_erneuern(BYTE *aktionen)
{
    if (aktionen == h2.fuer) return;
    h2.fuer = aktionen;
    h2.karte = h2.infos = 0;
    if (h2.je_pad && !cp.selbst && H2_EINSTELLUNGEN) h2_umschalten(aktionen, pad_an);
}

static BOOL h2_maus_bewegt(void)
{
    float *da = H2_ZAEHLER, x = da[0] - h2.maus[0], y = da[1] - h2.maus[1];
    BOOL kennt = cp.maus_kennt, weit = kennt && x * x + y * y >= 12 * 12;
    if (!kennt || weit || GetTickCount() - h2.maus_um > 500) {
        h2.maus[0] = da[0];
        h2.maus[1] = da[1];
        h2.maus_um = GetTickCount();
    }
    cp.maus_kennt = TRUE;
    return weit;
}

static DWORD __attribute__((fastcall)) h2_lesen(BYTE *eingabe, DWORD leer)
{
    BYTE *aktionen = H2_SYS ? H2_AKTIONEN : NULL;

    if (!aktionen) return ((PadRuf0_t)h2.alt_lesen)(eingabe, leer);
    if (!h2.erstes_mal_vorbei) {
        h2.erstes_mal_vorbei = TRUE;
        cp.selbst = H2_CONTROLLER;
    }
    if (!cp.selbst && z.aktiv && H2_EINSTELLUNGEN && *(DWORD **)aktionen == h2.aktionen_tabelle + 1 && h2_anmelden(eingabe)) {
        BOOL vorn = !park.fenster && im_vordergrund(), benutzt = pad_lesen();
        if (!vorn) cp.maus_kennt = FALSE;
        else if (!pad_an && benutzt) h2_umschalten(aktionen, TRUE);
        else if (pad_an && !benutzt && (cp.taste || h2_maus_bewegt())) h2_umschalten(aktionen, FALSE);
        cp.taste = FALSE;
    }
    h2.bild++;
    if (!pad_an || !(cp.jetzt.knoepfe & 0x20)) h2.zurueck_um = 0;
    else if (!h2.zurueck_um) {
        h2.zurueck_um = GetTickCount() | 1;
        h2.infos_bild = 0;
    } else if (!h2.infos_bild && GetTickCount() - h2.zurueck_um + 1 > 250) h2.infos_bild = h2.bild;
    return ((PadRuf0_t)h2.alt_lesen)(eingabe, leer);
}

static DWORD __attribute__((fastcall)) h2_anwenden(BYTE *aktionen, DWORD leer, DWORD liste)
{
    DWORD ergebnis = ((PadRuf1_t)h2.alt_anwenden)(aktionen, leer, liste);
    if (pad_an) h2_eintragen(aktionen, TRUE);
    return ergebnis;
}

static DWORD __attribute__((fastcall)) h2_aktiv(BYTE *aktionen, DWORD leer, DWORD nummer, DWORD art)
{
    DWORD ja = ((PadRuf2_t)h2.alt_aktiv)(aktionen, leer, nummer, art);
    if (!pad_an || !nummer) return ja;
    if (nummer == h2.infos) return h2.infos_bild == h2.bild ? ja : 0;
    if (nummer == h2.karte) return h2.infos_bild ? 0 : ja;
    return ja;
}

static void h2_figur_steuern(BYTE *figur)
{
    static const struct { DWORD ort; const char *was; } nummern[] = { { 0xCD8, "Run" }, { 0xC9C, "Sneak" }, { 0xCB4, "Crouch" } };
    DWORD *steuerung = *(DWORD **)(figur + 0x122E);
    BYTE *aktionen = H2_AKTIONEN;
    int i;

    if (!cp.selbst && steuerung && *steuerung == (pad_an ? h2.maus_tabelle : h2.pad_tabelle)) ((PadRuf0_t)h2.steuerung)(figur, 0);
    if (pad_an && aktionen) {
        *(DWORD *)(figur + 0xD90) = 0;
        for (i = 0; i < ANZAHL(nummern); i++) *(DWORD *)(figur + nummern[i].ort) = ((PadRuf1_t)METHODE(aktionen, H2_NUMMER))(aktionen, 0, (DWORD)nummern[i].was);
        h2.karte = ((PadRuf1_t)METHODE(aktionen, H2_NUMMER))(aktionen, 0, (DWORD)"Map");
        h2.infos = ((PadRuf1_t)METHODE(aktionen, H2_NUMMER))(aktionen, 0, (DWORD)"Briefing");
    } else if (h2.figur_pad) figur[0x1161] = 0;
    h2.figur_pad = pad_an;
}

static DWORD __attribute__((fastcall)) h2_figur(BYTE *figur, DWORD leer)
{
    if (!H2_UHR || !*(DWORD *)(H2_UHR + 0xF5)) h2.gespielt_um = GetTickCount() | 1;
    if (h2.da) h2_figur_steuern(figur);
    return ((PadRuf0_t)h2.schritt)(figur, leer);
}

static void maus_halten_hitman2(void)
{
    h2_klick_holt();
    if (h2.figur_da) im_bild_halten(!pad_an && h2.gespielt_um && GetTickCount() - h2.gespielt_um + 1 < 500);
}

static DWORD __attribute__((fastcall)) h2_zeiger(BYTE *ui, DWORD leer)
{
    static POINT zuletzt = { -32000, -32000 };
    float *ort = (float *)(ui + 0x70);
    int *gross = (int *)(H2_SYS + 0x64);
    RECT bild = h2_bild();
    POINT p;

    if (z.aktiv) {
        memcpy(ui + 0x78, H2_ZAEHLER, 8);
        if (!pad_an && !park.fenster && im_vordergrund() && GetCursorPos(&p) && (p.x != zuletzt.x || p.y != zuletzt.y) && PtInRect(&bild, p)) {
            zuletzt = p;
            ort[0] = (p.x - bild.left + 0.5f) * gross[0] / (bild.right - bild.left);
            ort[1] = (p.y - bild.top + 0.5f) * gross[1] / (bild.bottom - bild.top);
            ui[0x5F6] = 1;
        }
    }
    return ((PadRuf0_t)h2.zeiger)(ui, leer);
}

static DWORD h2_tabelle_von(BYTE *aufruf)
{
    BYTE *ziel;
    int i;
    if (*aufruf != 0xE8) return 0;
    ziel = aufruf + 5 + *(int *)(aufruf + 1);
    if (IsBadReadPtr(ziel, 0x20)) return 0;
    for (i = 0; i < 0x18; i++) if (ziel[i] == 0xC7 && ziel[i + 1] <= 0x07) return *(DWORD *)(ziel + i + 2);
    return 0;
}

static BOOL h2_finden(void)
{
    HMODULE exe = GetModuleHandleA(NULL);
    h2.eingabe_ort = (BYTE **)export_suchen(exe, "?g_pSysInput@@3PAVZSysInput@@A");
    h2.speicher_ort = (BYTE **)export_suchen(exe, "?g_pSysMem@@3PAVZSysMem@@A");
    h2.geraet_neu = h2_suchen("6A FF 68 ? ? ? ? 64 A1 00 00 00 00 50 64 89 25 00 00 00 00 51 53 56 8B F1 6A 02 89 74 24 0C E8");
    h2.steuerung = h2_suchen("6A FF 68 ? ? ? ? 64 A1 00 00 00 00 50 64 89 25 00 00 00 00 51 56 8B F1 8B 86 2E 12 00 00 85 C0 74 09 50 E8 ? ? ? ? 83 C4 04 A1");
    if (!h2.eingabe_ort || !h2.speicher_ort || !h2.geraet_neu || !h2.steuerung) return FALSE;
    h2.maus_tabelle = h2_tabelle_von(h2.steuerung + 0x55);
    h2.pad_tabelle = h2_tabelle_von(h2.steuerung + 0x79);
    return h2.maus_tabelle && h2.pad_tabelle && h2.maus_tabelle != h2.pad_tabelle;
}

static void h2_uhr_einbauen(void)
{
    BYTE *steam = h2_suchen("D8 8E 3C 19 00 00 D9 05 ? ? ? 00 D8 C9 E8 ? ? ? ? 8B 4E 28 03 C8 89 4E 28 D9 5E 2C");
    BYTE *cd = h2_suchen("D8 8E B8 18 00 00 D9 05 ? ? ? 00 D8 C9 E8 ? ? ? ? 8B 4E 28 03 C8 89 4E 28 D9 5E 2C");
    BYTE *ort = steam ? steam : cd;
    DWORD weit;

    if (!ort || (steam && cd)) return;
    ort += 14;
    uhr_original = (DWORD)ort + 5 + *(DWORD *)(ort + 1);
    if (!h2_passt((BYTE *)uhr_original, "55 8B EC 83 C4 F4 9B D9 7D FE 9B 66 8B 45 FE 80 CC 0C 66 89 45 FC")) return;
    weit = (DWORD)uhr_hier - (DWORD)ort - 5;
    h2.uhr_da = exe_schreiben(ort + 1, &weit, 4);
}

static void hitman2_figur_bild(void)
{
    static BOOL gesucht;
    BYTE *zahl;
    DWORD neu = (DWORD)h2_figur, zeiger = (DWORD)h2_zeiger;

    if (gesucht || !z.aktiv || !ist_hitman2()) return;
    gesucht = TRUE;
    h2.sys_ort = (BYTE **)export_suchen(GetModuleHandleA(NULL), "?g_pSysInterface@@3PAVZSysInterface@@A");
    h2.schritt = h2_suchen("83 EC 1C A1 ? ? ? ? 53 55 56 8B F1 8B 48 38 8B 96 62 0D 00 00 8D AE 62 0D 00 00");
    zahl = h2.sys_ort && h2.schritt ? h2_zahl_suchen((DWORD)h2.schritt) : NULL;
    h2.figur_da = zahl && exe_schreiben(zahl, &neu, 4);
    h2.zeiger = h2.sys_ort ? h2_suchen("A1 ? ? ? ? D9 80 E4 07 00 00 83 EC 08 56 8B F1 D8 66 78 57 8D BE 80 00 00 00 D9 1F") : NULL;
    zahl = h2.zeiger ? h2_zahl_suchen((DWORD)h2.zeiger) : NULL;
    if (!zahl || !exe_schreiben(zahl, &zeiger, 4)) h2.zeiger = NULL;
    if (GEBREMST) h2_uhr_einbauen();
}

static void hitman2_pad_bild(void)
{
    BYTE *eingabe, *aktionen;

    if (!z.aktiv || !h2.figur_da) return;
    if (!h2.gesucht) {
        h2.gesucht = TRUE;
        h2.geht_nicht = !h2_finden();
    }
    if (h2.geht_nicht || !H2_SYS || !(eingabe = *h2.eingabe_ort) || !(aktionen = H2_AKTIONEN)) return;
    if (!h2.da) {
        DWORD *te = *(DWORD **)eingabe, *ta = *(DWORD **)aktionen;
        BOOL passt = !IsBadReadPtr(te - 1, sizeof(h2.eingabe_tabelle)) && !IsBadReadPtr(ta - 1, sizeof(h2.aktionen_tabelle))
            && h2_passt((BYTE *)te[H2_LESEN], "83 EC 0C 56 8B F1 8B 4E 04 85 C9 74 3F")
            && h2_passt((BYTE *)ta[H2_ANWENDEN], "83 EC 0C 56 8B 74 24 14 85 F6 57 8B F9 74 39")
            && h2_passt((BYTE *)ta[H2_EINTRAGEN], "64 A1 00 00 00 00 6A FF 68 ? ? ? ? 50 64 89 25 00 00 00 00 83 EC 18")
            && h2_passt((BYTE *)ta[H2_AKTIV], "55 8B EC 56 8B F1 8B 4D 08 32 C0");
        if (!passt) {
            h2.geht_nicht = TRUE;
            return;
        }
        memcpy(h2.eingabe_tabelle, te - 1, sizeof(h2.eingabe_tabelle));
        memcpy(h2.aktionen_tabelle, ta - 1, sizeof(h2.aktionen_tabelle));
        h2.alt_lesen = te[H2_LESEN];
        h2.alt_anwenden = ta[H2_ANWENDEN];
        h2.alt_aktiv = ta[H2_AKTIV];
        h2.eintragen = ta[H2_EINTRAGEN];
        h2.eingabe_tabelle[1 + H2_LESEN] = (DWORD)h2_lesen;
        h2.aktionen_tabelle[1 + H2_ANWENDEN] = (DWORD)h2_anwenden;
        h2.aktionen_tabelle[1 + H2_AKTIV] = (DWORD)h2_aktiv;
        h2.da = TRUE;
    }
    if ((*(DWORD **)eingabe)[H2_LESEN] == h2.alt_lesen) *(DWORD **)eingabe = h2.eingabe_tabelle + 1;
    if ((*(DWORD **)aktionen)[H2_ANWENDEN] == h2.alt_anwenden) {
        *(DWORD **)aktionen = h2.aktionen_tabelle + 1;
        h2.fuer = NULL;
    }
    if (*(DWORD **)aktionen == h2.aktionen_tabelle + 1) h2_erneuern(aktionen);
}
