#define SPIEL_EINGABE (*(BYTE **)0x794580)
#define SPIEL_BELEGUNG (*(BYTE **)(SPIEL_SYS + 0x1961))
#define BELEGUNG_TABELLE 0x70D690
#define AKTIONEN_TABELLE 0x70E388
#define MIT_CONTROLLER (SPIEL_SYS[0x6A])
#define AKTIONEN (*(BYTE **)(SPIEL_SYS + 0x1711))

#define GERAETE_LESEN 0x411E50
#define BELEGUNG_ANWENDEN 0x407D50
#define FIGUR_TABELLE 0x7242B0
#define FIGUR_SCHRITT 0x535C70
#define FIGUR_STEUERUNG 0x535B90
#define STEUERUNG_MAUS 0x72509C
#define STEUERUNG_PAD 0x7250BC
#define GERAET_TABELLE 0x70E8E0

typedef DWORD (__attribute__((fastcall)) *PadRuf0_t)(void *, DWORD);
typedef DWORD (__attribute__((fastcall)) *PadRuf1_t)(void *, DWORD, DWORD);
typedef DWORD (__attribute__((fastcall)) *PadRuf2_t)(void *, DWORD, DWORD, DWORD);
typedef DWORD (__attribute__((fastcall)) *PadRuf3_t)(void *, DWORD, DWORD, DWORD, DWORD);
typedef DWORD (__attribute__((fastcall)) *PadRuf4_t)(void *, DWORD, DWORD, DWORD, DWORD, DWORD);
typedef void *(*PadSpeicher_t)(DWORD);
int abs(int);

enum { NIE, HALTEN, TIPPEN, LOSLASSEN, DRUECKEN };
static const char *const pad_wann[] = { "None", "Hold", "Tap", "Release", "HoldDown" };

static const struct { const char *was; int wann; const char *knopf; int wann_taste; const char *taste; } pad_belegung[] = {
    { "MoveUp",                HALTEN,    "GC_AXIS1_UP",    HALTEN,    "K_W" },
    { "MoveDown",              HALTEN,    "GC_AXIS1_DOWN",  HALTEN,    "K_S" },
    { "MoveLeft",              HALTEN,    "GC_AXIS1_LEFT",  HALTEN,    "K_A" },
    { "MoveRight",             HALTEN,    "GC_AXIS1_RIGHT", HALTEN,    "K_D" },
    { "TurnLeft",              HALTEN,    "GC_AXIS2_LEFT",  NIE,       NULL },
    { "TurnRight",             HALTEN,    "GC_AXIS2_RIGHT", NIE,       NULL },
    { "CameraLeft",            HALTEN,    "GC_AXIS2_LEFT",  NIE,       NULL },
    { "CameraRight",           HALTEN,    "GC_AXIS2_RIGHT", NIE,       NULL },
    { "CameraUp",              HALTEN,    "GC_AXIS2_UP",    NIE,       NULL },
    { "CameraDown",            HALTEN,    "GC_AXIS2_DOWN",  NIE,       NULL },
    { "LeanOutLeft",           HALTEN,    "GC_LEFT",        HALTEN,    "K_Z" },
    { "LeanOutRight",          HALTEN,    "GC_RIGHT",       HALTEN,    "K_C" },
    { "CameraDistanceZoomIn",  TIPPEN,    "GC_UP",          TIPPEN,    "M_WHEEL_UP" },
    { "CameraDistanceZoomOut", TIPPEN,    "GC_DOWN",        TIPPEN,    "M_WHEEL_DOWN" },
    { "DoAction",              TIPPEN,    "GC_CROSS",       TIPPEN,    "K_E" },
    { "AS_OpenSelection",      HALTEN,    "GC_CROSS",       HALTEN,    "K_E" },
    { "CloseKHole",            HALTEN,    "GC_CROSS",       HALTEN,    "K_E" },
    { "FireWeapon",            HALTEN,    "GC_RIGHT2",      HALTEN,    "M_LBUTTON" },
    { "ReloadWeapon",          TIPPEN,    "GC_RIGHT1",      TIPPEN,    "K_R" },
    { "DropItem",              TIPPEN,    "GC_CIRCLE",      LOSLASSEN, "K_G" },
    { "DropBody",              TIPPEN,    "GC_CIRCLE",      TIPPEN,    "M_RBUTTON" },
    { "CrouchSneak",           HALTEN,    "GC_LEFT2",       NIE,       NULL },
    { "ToggleCamera",          TIPPEN,    "GC_ABUTRIGHT",   TIPPEN,    "K_F1" },
    { "AimSpeed",              DRUECKEN,  "GC_ABUTLEFT",    NIE,       NULL },
    { "QI_OpenQuickInv",       HALTEN,    "GC_SQUARE",      TIPPEN,    "K_Q" },
    { "SelectForward",         TIPPEN,    "GC_UP",          TIPPEN,    "K_W" },
    { "SelectBackward",        TIPPEN,    "GC_DOWN",        TIPPEN,    "K_S" },
    { "SelectRight",           TIPPEN,    "GC_RIGHT",       TIPPEN,    "K_D" },
    { "SelectLeft",            TIPPEN,    "GC_LEFT",        TIPPEN,    "K_A" },
    { "IS_OpenSelection",      TIPPEN,    "GC_TRIANGLE",    TIPPEN,    "M_RBUTTON" },
    { "IS_CloseSelection",     TIPPEN,    "GC_TRIANGLE",    TIPPEN,    "M_RBUTTON" },
    { "IS_DropItem",           TIPPEN,    "GC_CIRCLE",      LOSLASSEN, "K_G" },
    { "IS_Equip",              LOSLASSEN, "GC_CROSS",       LOSLASSEN, "M_LBUTTON" },
    { "AnalogRight",           TIPPEN,    "GC_AXIS1_RIGHT", TIPPEN,    "K_RIGHT" },
    { "AnalogLeft",            TIPPEN,    "GC_AXIS1_LEFT",  TIPPEN,    "K_LEFT" },
    { "SniperZoomIn",          TIPPEN,    "GC_UP",          TIPPEN,    "M_WHEEL_UP" },
    { "SniperZoomOut",         TIPPEN,    "GC_DOWN",        TIPPEN,    "M_WHEEL_DOWN" },
    { "BinocularsZoomIn",      HALTEN,    "GC_UP",          TIPPEN,    "M_WHEEL_UP" },
    { "BinocularsZoomOut",     HALTEN,    "GC_DOWN",        TIPPEN,    "M_WHEEL_DOWN" },
    { "ScopeExit",             TIPPEN,    "GC_TRIANGLE",    LOSLASSEN, "M_RBUTTON" },
    { "Map",                   TIPPEN,    "GC_LEFT1",       TIPPEN,    "K_M" },
    { "MapCameraLeft",         HALTEN,    "GC_AXIS2_LEFT",  NIE,       NULL },
    { "MapCameraRight",        HALTEN,    "GC_AXIS2_RIGHT", NIE,       NULL },
    { "MapCameraUp",           HALTEN,    "GC_AXIS2_UP",    NIE,       NULL },
    { "MapCameraDown",         HALTEN,    "GC_AXIS2_DOWN",  NIE,       NULL },
    { "MapMoveUp",             HALTEN,    "GC_AXIS1_UP",    HALTEN,    "K_W" },
    { "MapMoveDown",           HALTEN,    "GC_AXIS1_DOWN",  HALTEN,    "K_S" },
    { "MapNext",               TIPPEN,    "GC_DOWN",        TIPPEN,    "M_WHEEL_DOWN" },
    { "MapPrev",               TIPPEN,    "GC_UP",          TIPPEN,    "M_WHEEL_UP" },
    { "Menu",                  TIPPEN,    "GC_START",       TIPPEN,    "K_ESCAPE" },
    { "Briefing",              TIPPEN,    "GC_SELECT",      TIPPEN,    "K_B" },
    { "ZW_UP",                 HALTEN,    "GC_UP",          HALTEN,    "K_UP" },
    { "ZW_DOWN",               HALTEN,    "GC_DOWN",        HALTEN,    "K_DOWN" },
    { "ZW_LEFT",               HALTEN,    "GC_LEFT",        HALTEN,    "K_LEFT" },
    { "ZW_RIGHT",              HALTEN,    "GC_RIGHT",       HALTEN,    "K_RIGHT" },
    { "ZW_SELECT",             HALTEN,    "GC_CROSS",       HALTEN,    "K_RETURN" },
    { "ZW_CANCEL",             HALTEN,    "GC_TRIANGLE",    TIPPEN,    "K_ESCAPE" },
    { "StartButton",           LOSLASSEN, "GC_START",       LOSLASSEN, "K_ESCAPE" },
    { "DropCutSequence",       LOSLASSEN, "GC_TRIANGLE",    TIPPEN,    "K_ESCAPE" },
    { "DropCutSequence2",      LOSLASSEN, "GC_CROSS",       TIPPEN,    "K_ESCAPE" },
    { "DropCutSequence3",      LOSLASSEN, "GC_START",       TIPPEN,    "K_ESCAPE" },
    { "OverrideMap",           HALTEN,    "GC_LEFT2",       HALTEN,    "K_M" },
};

static BYTE pad_liste[0x28], tasten_liste[0x28];
static BOOL pad_listen_da;

static void belegung_lesen(BYTE *liste, BOOL knoepfe)
{
    static BYTE leser[0x260];
    static char text[ANZAHL(pad_belegung) * 130 + 100];
    BYTE *belegung = SPIEL_BELEGUNG;
    DWORD vorher = *(DWORD *)(belegung + 0xBC);
    int i, n;

    ((PadRuf2_t)0x60E0E0)(liste, 0, 8, 13);
    n = wsprintfA(text, "<Settings>\n<Controls>\n");
    for (i = 0; i < ANZAHL(pad_belegung); i++) {
        const char *taste = knoepfe ? pad_belegung[i].knopf : pad_belegung[i].taste;
        n += wsprintfA(text + n, "<Mapping Action=\"%s\" Activation=\"%s\">\n", pad_belegung[i].was,
                       pad_wann[knoepfe ? pad_belegung[i].wann : pad_belegung[i].wann_taste]);
        if (taste) n += wsprintfA(text + n, "<Key SCode=\"%s\" Device=\"%s\"/>\n", taste, knoepfe ? "GameController" : *taste == 'M' ? "Mouse" : "Keyboard");
        n += wsprintfA(text + n, "</Mapping>\n");
    }
    n += wsprintfA(text + n, "</Controls>\n</Settings>\n");

    memset(leser, 0, sizeof(leser));
    ((PadRuf2_t)0x405DE0)(leser, 0, (DWORD)belegung, (DWORD)"");
    *(DWORD *)(leser + 0x35) = 0;
    leser[0x39] = leser[0x3A] = 0;
    memset(leser + 0x14, 0xFF, 32);
    memset(leser + 0x3B, 0, 12);
    *(DWORD *)(leser + 0x0C) = 0;
    *(DWORD *)(belegung + 0xBC) = (DWORD)liste;
    ((PadRuf3_t)0x60FEA0)(leser, 0, (DWORD)text, n, 1);
    *(DWORD *)(belegung + 0xBC) = vorher;
    ((PadRuf0_t)0x405EA0)(leser, 0);
}

typedef struct { WORD knoepfe; BYTE lt, rt; short lx, ly, rx, ry; } PadStand;
typedef struct { DWORD nummer; PadStand s; } PadMeldung;
typedef DWORD (WINAPI *PadLesen_t)(DWORD, PadMeldung *);

static struct {
    void *alt_lesen, *alt_anwenden;
    PadLesen_t lesen;
    BOOL gesucht, selbst;
    PadStand stand[4], jetzt;
    BOOL da[4], stick[4];
    int naechster, welcher;
    DWORD gesucht_um;
    BYTE *geraet;
    DWORD tabelle[13];
    BOOL taste;
    POINT maus;
    BOOL maus_kennt;
    DWORD maus_um;
} cp;

static void pad_xinput_suchen(void)
{
    static const char *const namen[] = { "xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll" };
    int i;
    if (cp.gesucht) return;
    cp.gesucht = TRUE;
    for (i = 0; i < ANZAHL(namen) && !cp.lesen; i++) {
        HMODULE dll = LoadLibraryA(namen[i]);
        if (dll) cp.lesen = (PadLesen_t)export_suchen(dll, "XInputGetState");
    }
}

static BOOL pad_weit(short x, short y, int grenze)
{
    return (double)x * x + (double)y * y > (double)grenze * grenze;
}

static BOOL pad_lesen(void)
{
    BOOL benutzt = FALSE, suchen = GetTickCount() - cp.gesucht_um > 500;
    int i;

    pad_xinput_suchen();
    if (!cp.lesen) return FALSE;
    if (suchen) {
        cp.gesucht_um = GetTickCount();
        cp.naechster = (cp.naechster + 1) & 3;
    }
    for (i = 0; i < 4; i++) {
        PadMeldung m;
        PadStand *alt = &cp.stand[i];
        BOOL war_da = cp.da[i], neu, stick;
        if (!war_da && !(suchen && i == cp.naechster)) continue;
        memset(&m, 0, sizeof(m));
        cp.da[i] = cp.lesen(i, &m) == ERROR_SUCCESS;
        if (!cp.da[i]) {
            memset(alt, 0, sizeof(*alt));
            cp.stick[i] = FALSE;
            continue;
        }
        stick = pad_weit(m.s.lx, m.s.ly, cp.stick[i] ? 9000 : 16000) || pad_weit(m.s.rx, m.s.ry, cp.stick[i] ? 9000 : 16000);
        neu = (m.s.knoepfe & ~alt->knoepfe & 0xF3FF) || (m.s.lt >= 80 && alt->lt < 80) || (m.s.rt >= 80 && alt->rt < 80) || (stick && !cp.stick[i]);
        *alt = m.s;
        cp.stick[i] = stick;
        if (neu && war_da) {
            cp.welcher = i;
            benutzt = TRUE;
        }
    }
    cp.jetzt = cp.stand[cp.welcher];
    return benutzt;
}

static void pad_achse(short x, short y, int ruhe, float *zx, float *zy)
{
    double l = c_wurzel((double)x * x + (double)y * y), f;
    *zx = *zy = 0;
    if (l <= ruhe) return;
    f = ((l > 32767 ? 32767 : l) - ruhe) / (32767 - ruhe) / l;
    *zx = (float)(x * f);
    *zy = (float)(-y * f);
}

static DWORD __attribute__((fastcall)) pad_geraet_lesen(BYTE *g, DWORD leer)
{
    static const WORD knoepfe[16] = { 0x8000, 0x2000, 0x1000, 0x4000, 0, 0, 0x100, 0x200, 0x20, 0x40, 0x80, 0x10, 1, 8, 2, 4 };
    static const PadStand nichts;
    const PadStand *s = pad_an && !park.fenster && im_vordergrund() ? &cp.jetzt : &nichts;
    float *knopf = (float *)(g + 0x62);
    int i;

    g[0x10] = g[0x11] = 1;
    pad_achse(s->lx, s->ly, 7849, (float *)(g + 0x42), (float *)(g + 0x4A));
    pad_achse(s->rx, s->ry, 8689, (float *)(g + 0x46), (float *)(g + 0x4E));
    *(float *)(g + 0x5A) = -1;
    for (i = 0; i < 16; i++) knopf[i] = s->knoepfe & knoepfe[i] ? 1.0f : 0.0f;
    knopf[4] = s->lt >= 80 ? 1.0f : 0.0f;
    knopf[5] = s->rt >= 80 ? 1.0f : 0.0f;
    return 1;
}

static DWORD __attribute__((fastcall)) pad_geraet_nichts0(BYTE *g, DWORD leer) { return 1; }
static DWORD __attribute__((fastcall)) pad_geraet_nichts1(BYTE *g, DWORD leer, DWORD a) { return 1; }
static DWORD __attribute__((fastcall)) pad_geraet_nichts2(BYTE *g, DWORD leer, DWORD a, DWORD b) { return 1; }

static DWORD __attribute__((fastcall)) pad_geraet_weg(BYTE *g, DWORD leer, DWORD a)
{
    if (g == cp.geraet) cp.geraet = NULL;
    *(DWORD *)g = GERAET_TABELLE;
    return ((PadRuf1_t)*(DWORD *)GERAET_TABELLE)(g, leer, a);
}

static BOOL pad_anmelden(BYTE *eingabe)
{
    void *liste;
    BYTE *g;

    if (cp.geraet) return TRUE;
    if (!*(void **)(eingabe + 4)) return FALSE;
    g = (BYTE *)((PadSpeicher_t)0x4127B0)(0xCA);
    liste = ((PadSpeicher_t)0x410DA0)(0x1C);
    if (!g || !liste) return FALSE;
    ((PadRuf4_t)0x412960)(g, 0, 0x636F6C64, 0x626F6F74, 0x70616431, 0x1);
    memcpy(cp.tabelle, (void *)GERAET_TABELLE, sizeof(cp.tabelle));
    cp.tabelle[0] = (DWORD)pad_geraet_weg;
    cp.tabelle[1] = (DWORD)pad_geraet_nichts1;
    cp.tabelle[2] = cp.tabelle[3] = cp.tabelle[4] = (DWORD)pad_geraet_nichts0;
    cp.tabelle[5] = (DWORD)pad_geraet_lesen;
    cp.tabelle[7] = (DWORD)pad_geraet_nichts2;
    *(DWORD **)g = cp.tabelle;
    pad_geraet_lesen(g, 0);
    ((PadRuf2_t)0x60CEE0)(liste, 0, 2, 0);
    ((PadRuf1_t)METHODE(liste, 1))(liste, 0, (DWORD)g);
    ((PadRuf1_t)METHODE(*(void **)(eingabe + 4), 1))(*(void **)(eingabe + 4), 0, (DWORD)g);
    *(void **)(eingabe + 0x10) = liste;
    *(DWORD *)(eingabe + 0x20) = 0;
    *(DWORD *)(eingabe + 0x24) &= ~1;
    cp.geraet = g;
    return TRUE;
}

static void pad_umschalten(BOOL an)
{
    PadRuf1_t anwenden = (PadRuf1_t)cp.alt_anwenden;
    BYTE *belegung = SPIEL_BELEGUNG;

    if (!pad_listen_da) {
        belegung_lesen(pad_liste, TRUE);
        belegung_lesen(tasten_liste, FALSE);
        pad_listen_da = TRUE;
    }
    pad_an = an;
    pad_gewechselt = GetTickCount() - cm.zeiger_um < 300;
    MIT_CONTROLLER = an;
    cp.maus_kennt = FALSE;
    belegung[0x150] = !an;
    anwenden(AKTIONEN, 0, (DWORD)(an ? pad_liste : tasten_liste));
    if (!an) anwenden(AKTIONEN, 0, (DWORD)(belegung + 0xC0));
}

static void pad_meldung(UINT meldung, LPARAM l)
{
    switch (meldung) {
    case WM_KEYDOWN:
        if (!(l & 0x40000000)) cp.taste = TRUE;
        break;
    case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: case WM_MBUTTONDOWN: case WM_MOUSEWHEEL:
        cp.taste = TRUE;
    }
}

static BOOL pad_maus_bewegt(void)
{
    RECT bild = z.sicht;
    POINT da;
    BOOL kennt = cp.maus_kennt, weit;

    cp.maus_kennt = FALSE;
    OffsetRect(&bild, z.schirm.left, z.schirm.top);
    if (maus_haelt || !GetCursorPos(&da) || !PtInRect(&bild, da)) return FALSE;
    cp.maus_kennt = TRUE;
    weit = kennt && abs(da.x - cp.maus.x) + abs(da.y - cp.maus.y) >= 12;
    if (!kennt || weit || GetTickCount() - cp.maus_um > 500) {
        cp.maus = da;
        cp.maus_um = GetTickCount();
    }
    return weit;
}

static DWORD __attribute__((fastcall)) neu_geraete_lesen(BYTE *eingabe, DWORD leer)
{
    static BOOL erstes_mal = TRUE;
    BYTE *belegung;

    if (!SPIEL_SYS) return ((PadRuf0_t)cp.alt_lesen)(eingabe, leer);
    belegung = SPIEL_BELEGUNG;
    if (erstes_mal) {
        erstes_mal = FALSE;
        cp.selbst = MIT_CONTROLLER;
    }
    if (!cp.selbst && z.aktiv && belegung && *(DWORD *)belegung == BELEGUNG_TABELLE && AKTIONEN && *(DWORD *)AKTIONEN == AKTIONEN_TABELLE
        && eingabe == SPIEL_EINGABE && pad_anmelden(eingabe)) {
        BOOL vorn = !park.fenster && im_vordergrund(), benutzt = pad_lesen();
        if (!vorn) cp.maus_kennt = FALSE;
        else if (!pad_an && benutzt) pad_umschalten(TRUE);
        else if (pad_an && !benutzt && (cp.taste || pad_maus_bewegt())) pad_umschalten(FALSE);
        cp.taste = FALSE;
        if (pad_an) {
            *(DWORD *)(belegung + 0xBC) = (DWORD)(belegung + 0xC0);
            *(DWORD *)(SPIEL_SYS + 0x6D) = 0;
        }
    }
    return ((PadRuf0_t)cp.alt_lesen)(eingabe, leer);
}

static DWORD __attribute__((fastcall)) neu_anwenden(BYTE *aktionen, DWORD leer, DWORD liste)
{
    return ((PadRuf1_t)cp.alt_anwenden)(aktionen, leer, pad_an && liste ? (DWORD)pad_liste : liste);
}

static DWORD __attribute__((fastcall)) neu_figur(BYTE *figur, DWORD leer)
{
    DWORD *steuerung = *(DWORD **)(figur + 0x144C);
    if (!cp.selbst && steuerung && *steuerung == (pad_an ? STEUERUNG_MAUS : STEUERUNG_PAD)) ((PadRuf0_t)FIGUR_STEUERUNG)(figur, 0);
    return ((PadRuf0_t)FIGUR_SCHRITT)(figur, leer);
}

static BOOL pad_passt(void)
{
    static const struct { DWORD ort; int laenge; const char *bytes; } stellen[] = {
        { GERAETE_LESEN, 6, "\x83\xEC\x0C\x56\x8B\xF1" },
        { BELEGUNG_ANWENDEN, 8, "\x83\xEC\x0C\x56\x8B\x74\x24\x14" },
        { FIGUR_TABELLE, 4, "\x70\x5C\x53\x00" },
        { FIGUR_SCHRITT, 8, "\x83\xEC\x20\x53\x55\x56\x8B\xF1" },
        { FIGUR_STEUERUNG, 7, "\x6A\xFF\x68\x61\x59\x70\x00" },
        { ZEIGER_ZEIGEN, 12, "\x56\x8B\xF1\x8B\x46\x58\x8B\x0D\x7C\x45\x79\x00" },
        { 0x4127B0, 14, "\x8B\x0D\x70\x45\x79\x00\x85\xC9\x74\x0B\x8B\x54\x24\x04" },
        { 0x410DA0, 14, "\x8B\x0D\x70\x45\x79\x00\x85\xC9\x74\x0B\x8B\x54\x24\x04" },
        { 0x412960, 7, "\x6A\xFF\x68\x03\xD7\x6F\x00" },
        { 0x60CEE0, 15, "\x8B\x54\x24\x04\x83\xFA\x01\x8B\xC1\xC7\x00\x64\xC6\x72\x00" },
        { 0x60E0E0, 14, "\x8B\x44\x24\x08\x56\x8B\xF1\x8B\x4C\x24\x08\x83\xC0\x02" },
        { 0x405DE0, 7, "\x6A\xFF\x68\xCA\xCD\x6F\x00" },
        { 0x405EA0, 7, "\x6A\xFF\x68\x1A\xCE\x6F\x00" },
        { 0x60FEA0, 13, "\x8B\x44\x24\x0C\x8B\x54\x24\x08\x8B\x49\x04\x50\x52" },
        { GERAET_TABELLE, 52, "\x60\x2A\x41\x00\xE0\x2A\x41\x00\xE0\x2B\x41\x00\x10\x2C\x41\x00\x60\x2C\x41\x00\x80\x2C\x41\x00\xA0\x30\x41\x00"
                              "\x10\x30\x41\x00\x00\x30\x41\x00\xA0\x31\x41\x00\xC0\x31\x41\x00\x60\x0E\x41\x00\x70\x0E\x41\x00" },
    };
    int i;
    for (i = 0; i < ANZAHL(stellen); i++) if (!steht_da(stellen[i].ort, stellen[i].bytes, stellen[i].laenge)) return FALSE;
    return TRUE;
}

static void contracts_pad_einbauen(void)
{
    DWORD neu = (DWORD)neu_figur;
    if (cp.alt_lesen || !cm.alt || !pad_passt()) return;
    cp.alt_anwenden = funktion_umlenken(BELEGUNG_ANWENDEN, "\x83\xEC\x0C\x56\x8B\x74\x24\x14", 8, neu_anwenden);
    if (!cp.alt_anwenden || !exe_schreiben((BYTE *)FIGUR_TABELLE, &neu, 4)) return;
    cp.alt_lesen = funktion_umlenken(GERAETE_LESEN, "\x83\xEC\x0C\x56\x8B\xF1", 6, neu_geraete_lesen);
}
