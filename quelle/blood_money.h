static struct {
    BYTE **sys_ort;
    DWORD zeiger, figur, seitwaerts;
    DWORD menue_um, gespielt_um;
} bm;

static BOOL bp_zeiger_bewegen(float *ort, const int *gross);
static BYTE *bp_andere_steuerung(BYTE *steuerung, BOOL konsole);
static void blood_pad_einbauen(void);

static DWORD __attribute__((fastcall)) bm_zeiger(BYTE *menue, DWORD leer)
{
    static POINT zuletzt = { -32000, -32000 };
    static BYTE *dort;
    float *ort = (float *)(menue + 0x60);
    int *gross = (int *)(*bm.sys_ort + 0x84);
    RECT bild = h2_bild();
    POINT p;

    bm.menue_um = GetTickCount() | 1;
    if (z.aktiv) {
        memset(menue + 0x70, 0, 8);
        if (pad_an) {
            if (bp_zeiger_bewegen(ort, gross)) menue[0x1E1] = 1;
        } else if (!park.fenster && im_vordergrund() && GetCursorPos(&p) && (p.x != zuletzt.x || p.y != zuletzt.y || menue != dort) && PtInRect(&bild, p)) {
            zuletzt = p;
            dort = menue;
            ort[0] = (p.x - bild.left + 0.5f) * gross[0] / (bild.right - bild.left);
            ort[1] = (p.y - bild.top + 0.5f) * gross[1] / (bild.bottom - bild.top);
            menue[0x1E1] = 1;
        }
    }
    return ((PadRuf0_t)bm.zeiger)(menue, leer);
}

static DWORD __attribute__((fastcall)) bm_figur(BYTE *steuerung, DWORD leer)
{
    BYTE *konsole = pad_an ? bp_andere_steuerung(steuerung, TRUE) : NULL;
    bm.gespielt_um = GetTickCount() | 1;
    if (konsole) return ((PadRuf0_t)**(DWORD **)konsole)(konsole, leer);
    return ((PadRuf0_t)bm.figur)(steuerung, leer);
}

static DWORD __attribute__((fastcall)) bm_seitwaerts(BYTE *steuerung, DWORD leer)
{
    BYTE *konsole = pad_an ? bp_andere_steuerung(steuerung, TRUE) : NULL;
    bm.gespielt_um = GetTickCount() | 1;
    if (konsole) return ((PadRuf0_t)**(DWORD **)konsole)(konsole, leer);
    return ((PadRuf0_t)bm.seitwaerts)(steuerung, leer);
}

static void maus_halten_blood(void)
{
    DWORD jetzt = GetTickCount();
    if (bm.figur) im_bild_halten(!pad_an && bm.gespielt_um && jetzt - bm.gespielt_um + 1 < 500 && !(bm.menue_um && jetzt - bm.menue_um + 1 < 300));
}

static DWORD *bm_seitwaerts_suchen(DWORD *normal)
{
    BYTE *p, *ende = NULL;
    while (exe_stueck(&p, &ende))
        for (p = (BYTE *)(((DWORD)p + 7) & ~3u); p + 4 <= ende; p += 4)
            if (*(DWORD *)p == normal[1] && h2_passt(*(BYTE **)(p - 4), "56 8B F1 E8 ? ? ? ? 8B CE 5E E9")) return (DWORD *)(p - 4);
    return NULL;
}

typedef struct { DWORD breite, hoehe, farben, form, null; } BmGroesse;
typedef UINT (WINAPI *ModiZahl_t)(void *, UINT, DWORD);
typedef HRESULT (WINAPI *Modus_t)(void *, UINT, DWORD, UINT, D3DDISPLAYMODE *);
typedef HRESULT (WINAPI *Desktop_t)(void *, UINT, D3DDISPLAYMODE *);

static BOOL bm_bildschirm_kann(void *d3d, UINT breite, UINT hoehe)
{
    D3DDISPLAYMODE m;
    UINT i, anzahl = ((ModiZahl_t)METHODE(d3d, D3D_GetAdapterModeCount))(d3d, 0, D3DFMT_X8R8G8B8);
    for (i = 0; i < anzahl; i++)
        if (SUCCEEDED(((Modus_t)METHODE(d3d, D3D_EnumAdapterModes))(d3d, 0, D3DFMT_X8R8G8B8, i, &m)) && m.Width == breite && m.Height == hoehe) return TRUE;
    return FALSE;
}

static BmGroesse *bm_groesse(BmGroesse *liste, UINT breite, UINT hoehe)
{
    for (; liste->breite; liste++) if (liste->breite == breite && liste->hoehe == hoehe) return liste;
    return NULL;
}

static void blood_aufloesungen(void *d3d)
{
    static const DWORD anfang[] = { 800, 600, 32, 0, 0, 1024, 768, 32, 0, 0, 1280, 960, 32, 0, 0 };
    BmGroesse *liste = NULL, *frei, neu;
    BYTE *p, *ende = NULL;
    D3DDISPLAYMODE m, beste, desktop;
    UINT i, anzahl, wert, hoechster;

    while (!liste && exe_stueck(&p, &ende))
        for (p = (BYTE *)(((DWORD)p + 3) & ~3u); p + 17 * sizeof(*liste) <= ende; p += 4)
            if (!memcmp(p, anfang, sizeof(anfang))) { liste = (BmGroesse *)p; break; }
    if (!liste || liste[16].breite) return;
    for (i = 0; i < 16; i++) if (!liste[i].breite || liste[i].farben != 32 || liste[i].form > 3 || liste[i].null) return;

    anzahl = ((ModiZahl_t)METHODE(d3d, D3D_GetAdapterModeCount))(d3d, 0, D3DFMT_X8R8G8B8);
    if (FAILED(((Desktop_t)METHODE(d3d, D3D_GetAdapterDisplayMode))(d3d, 0, &desktop))) memset(&desktop, 0, sizeof(desktop));
    for (frei = liste; ; frei++) {
        while (frei->breite && bm_bildschirm_kann(d3d, frei->breite, frei->hoehe)) frei++;
        if (!frei->breite) return;
        hoechster = 0;
        for (i = 0; i < anzahl; i++) {
            if (FAILED(((Modus_t)METHODE(d3d, D3D_EnumAdapterModes))(d3d, 0, D3DFMT_X8R8G8B8, i, &m)) || m.Width <= 1920 || m.Width <= m.Height) continue;
            wert = m.Width == desktop.Width && m.Height == desktop.Height ? 0xFFFFFFFF : m.Width * m.Height;
            if (wert > hoechster && !bm_groesse(liste, m.Width, m.Height)) { beste = m; hoechster = wert; }
        }
        if (!hoechster) return;
        neu = *frei;
        neu.breite = beste.Width;
        neu.hoehe = beste.Height;
        i = beste.Width * 100 / beste.Height;
        neu.form = i >= 170 ? 2 : i >= 150 ? 3 : i >= 130 ? 0 : 1;
        if (!exe_schreiben((BYTE *)frei, &neu, sizeof(neu))) return;
    }
}

static void blood_bild(void)
{
    static BOOL gesucht;
    BYTE *setzen, *f;
    DWORD *zahl, neu;

    if (gesucht || !z.aktiv || !ist_blood_money()) return;
    gesucht = TRUE;
    setzen = h2_suchen("55 8B EC 83 E4 F8 83 EC 7C A1 ? ? ? ? DB 80 84 00 00 00 53 56 57 D9 5C 24 0C 8B F9");
    f = h2_suchen("83 EC 08 56 8B F1 8B 86 80 00 00 00 57 8D 7E 70 50 8B CF E8 ? ? ? ? 8B 16 8D 44 24 08 50 8B CE FF 92 9C 02 00 00");
    zahl = setzen && f ? (DWORD *)h2_zahl_suchen((DWORD)f) : NULL;
    if (zahl) {
        bm.sys_ort = *(BYTE ***)(setzen + 10);
        bm.zeiger = (DWORD)f;
        neu = (DWORD)bm_zeiger;
        if (IsBadReadPtr(bm.sys_ort, 4) || !exe_schreiben((BYTE *)zahl, &neu, 4)) bm.zeiger = 0;
    }
    f = bm.zeiger ? h2_suchen("83 EC 08 53 56 8B F1 8B 06 33 DB 53 FF 50 10 B9 ? ? ? ? E8 ? ? ? ? D9 5E 04") : NULL;
    zahl = f ? (DWORD *)h2_zahl_suchen((DWORD)f) : NULL;
    if (!zahl) return;
    bm.figur = (DWORD)f;
    neu = (DWORD)bm_figur;
    if (!exe_schreiben((BYTE *)zahl, &neu, 4)) { bm.figur = 0; return; }
    zahl = bm_seitwaerts_suchen(zahl);
    if (zahl) {
        bm.seitwaerts = *zahl;
        neu = (DWORD)bm_seitwaerts;
        exe_schreiben((BYTE *)zahl, &neu, 4);
    }
    if (CONTROLLER) blood_pad_einbauen();
}