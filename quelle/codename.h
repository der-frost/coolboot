#define CN_FENSTER(o) (*(HWND *)((o) + 0x14))
#define CN_GROESSE(o) ((int *)((o) + 0x83))
#define CN_ZAEHLER(sys) ((float *)((sys) + 0xA95))
#define CN_ORT(m) ((double *)((m) + 0xD6))
#define CN_GEZAEHLT(m) ((double *)((m) + 0xE6))
#define CN_TEMPO(m) (*(float *)((m) + 0x116))
#define CN_SICHTBAR(m) (*((m) + 0xD1))
#define CN_MENUETABELLE 0x1F86E8
#define CN_BEWEGEN 0x1F8B80

typedef DWORD (__attribute__((fastcall)) *CnBewegen_t)(BYTE *, DWORD);

static struct {
    BOOL war_menue;
    DWORD menue_um;
    BYTE *menue;
    BYTE *dlc;
    CnBewegen_t bewegen;
    POINT gefuehrt;
    BOOL gefuehrt_kennt;
    POINT zuletzt;
    BOOL zuletzt_kennt;
} cn;

static BYTE *cn_objekt(BYTE **sys)
{
    BYTE *s = z.aktiv ? cn_system() : NULL, *o, *dll = cn_zeichner();

    if (!s) return NULL;
    o = *(BYTE **)(s + 0x37E5);
    if (!o || IsBadReadPtr(o, 0x8B) || CN_FENSTER(o) != z.fenster) return NULL;
    if (*(BYTE **)o != dll + 0x351F8 && *(BYTE **)o != dll + 0x35D70) return NULL;
    if (sys) *sys = s;
    return o;
}

static void cn_fuehren(BYTE *sys, BYTE *o, BYTE *m)
{
    int b = z.sicht.right - z.sicht.left, h = z.sicht.bottom - z.sicht.top;
    double tempo = CN_TEMPO(m), ziel, neu;
    POINT da;

    if (tempo < 0.01 || tempo > 100 || b < 1 || h < 1) return;
    if (maus_haelt || park.fenster || !im_vordergrund() || !GetCursorPos(&da)) {
        CN_ZAEHLER(sys)[0] = (float)CN_GEZAEHLT(m)[0];
        CN_ZAEHLER(sys)[1] = (float)CN_GEZAEHLT(m)[1];
        return;
    }
    if (cn.gefuehrt_kennt && da.x == cn.gefuehrt.x && da.y == cn.gefuehrt.y) return;
    cn.gefuehrt = da;
    cn.gefuehrt_kennt = TRUE;
    da.x -= z.schirm.left + z.sicht.left;
    da.y -= z.schirm.top + z.sicht.top;
    if (da.x < 0 || da.y < 0 || da.x >= b || da.y >= h) return;
    ziel = (da.x + 0.5) * CN_GROESSE(o)[0] / b;
    neu = CN_GEZAEHLT(m)[0] + (ziel - CN_ORT(m)[0]) / tempo;
    CN_ZAEHLER(sys)[0] = (float)neu;
    ziel = (da.y + 0.5) * CN_GROESSE(o)[1] / h;
    neu = CN_GEZAEHLT(m)[1] + (ziel - CN_ORT(m)[1]) / tempo;
    CN_ZAEHLER(sys)[1] = (float)neu;
}

static DWORD __attribute__((fastcall)) cn_menuezeiger(BYTE *m, DWORD leer)
{
    BYTE *sys, *o = cn_objekt(&sys);

    if (o && CN_SICHTBAR(m)) {
        cn.menue = m;
        cn.menue_um = GetTickCount();
        cn.war_menue = TRUE;
        cn_fuehren(sys, o, m);
    }
    return cn.bewegen(m, leer);
}

static BOOL cn_ist_menue(void)
{
    return cn.war_menue && GetTickCount() - cn.menue_um < 300;
}

static void cn_menue_einbauen(BYTE *dlc)
{
    BYTE **platz;

    if (!dlc || dlc == cn.dlc) return;
    cn.dlc = dlc;
    if (cn_dateigroesse(dlc) < 0x274000) return;
    cn_spiel_einbauen(dlc);
    platz = (BYTE **)(dlc + CN_BEWEGEN);
    if (*platz != dlc + 0x859A0 || dlc[0x859A0] != 0xA1 || memcmp(dlc + 0x859A5, "\x83\xEC\x10\x56\x8B\xF1", 6)) return;
    cn.bewegen = (CnBewegen_t)*platz;
    zeiger_tauschen((void **)platz, cn_menuezeiger);
}

typedef struct { USHORT laenge, platz; WCHAR *text; } CnText;
typedef struct { ULONG leer; const CnText *pfad, *name; BYTE *dll; ULONG groesse; } CnGeladen;

static void CALLBACK cn_geladen(ULONG grund, const CnGeladen *was, void *leer)
{
    static const WCHAR name[] = L"HitmanDlc.dlc";
    if (grund == 1 && was->name->laenge == sizeof(name) - 2 && !_wcsnicmp(was->name->text, name, ANZAHL(name) - 1)) cn_menue_einbauen(was->dll);
}

static void cn_mithoeren(void)
{
    typedef LONG (WINAPI *Anmelden_t)(ULONG, void *, void *, void **);
    static void *marke;
    Anmelden_t anmelden = (Anmelden_t)GetProcAddress(GetModuleHandleA("ntdll.dll"), "LdrRegisterDllNotification");
    if (!marke && anmelden) anmelden(0, cn_geladen, NULL, &marke);
}

static BOOL codename_maus(POINT *p)
{
    BYTE *sys, *o = cn_objekt(&sys);
    POINT da = *p, vorher = cn.zuletzt;
    BOOL kennt = cn.zuletzt_kennt;

    if (!o || !cn.bewegen) return FALSE;
    p->x = CN_GROESSE(o)[0] / 2;
    p->y = CN_GROESSE(o)[1] / 2;
    cn.zuletzt = da;
    cn.zuletzt_kennt = !park.fenster && im_vordergrund();
    if (!cn.zuletzt_kennt) return TRUE;

    if (cn_ist_menue()) {
        if (cn.menue && !IsBadReadPtr(cn.menue, 0x11A) && *(BYTE **)cn.menue == cn.dlc + CN_MENUETABELLE) cn_fuehren(sys, o, cn.menue);
        return TRUE;
    }
    if (maus_haelt) {
        kennt = z.maus_gesetzt;
        vorher = z.maus_schirm;
    }
    if (kennt) {
        p->x += da.x - vorher.x;
        p->y += da.y - vorher.y;
    }
    return TRUE;
}

static BOOL codename_maus_setzen(void)
{
    return cn.bewegen && cn_objekt(NULL) && !park.fenster && (!maus_haelt || cn_ist_menue());
}

static BOOL codename_zeiger(void)
{
    RECT bild = z.sicht;
    POINT p;

    if (!cn.bewegen || !cn_objekt(NULL)) return FALSE;
    OffsetRect(&bild, z.schirm.left, z.schirm.top);
    SetCursor(im_vordergrund() && GetCursorPos(&p) && PtInRect(&bild, p) ? NULL : LoadCursorA(NULL, (LPCSTR)IDC_ARROW));
    return TRUE;
}

static void cn_groesse_melden(BYTE *o)
{
    static int breite, hoehe;

    if (CN_GROESSE(o)[0] == z.breite && CN_GROESSE(o)[1] == z.hoehe) return;
    if (breite == z.breite && hoehe == z.hoehe) return;
    breite = z.breite;
    hoehe = z.hoehe;
    z.neue_groesse = TRUE;
    groesse_melden();
}

static void cn_bild_richten(void)
{
    BYTE *sys, *o = cn_objekt(&sys);
    if (cb.soll.b == cb.gewaehlt.b && cb.soll.h == cb.gewaehlt.h) return;
    if (!o || CN_JETZT(sys)[0] != z.breite || CN_JETZT(sys)[1] != z.hoehe) return;
    CN_GROESSE(o)[0] = z.breite;
    CN_GROESSE(o)[1] = z.hoehe;
}

static void maus_halten_codename(void)
{
    BYTE *o = cn_objekt(NULL), *m = cn.menue;
    BOOL menue, hielt = maus_haelt;
    int b = z.sicht.right - z.sicht.left, h = z.sicht.bottom - z.sicht.top, x, y;

    cn_menue_einbauen((BYTE *)GetModuleHandleA("HitmanDlc.dlc"));
    menue = cn_ist_menue();
    if (o) cn_groesse_melden(o);
    cn_bild_richten();
    if (!im_vordergrund()) cn.zuletzt_kennt = FALSE;
    im_bild_halten(o && cn.war_menue && !menue);
    if (maus_haelt && (!hielt || !z.maus_gesetzt)) neu_SetCursorPos(CN_GROESSE(o)[0] / 2, CN_GROESSE(o)[1] / 2);
    if (hielt && menue && !park.fenster && im_vordergrund() && !IsBadReadPtr(m, 0x11A)) {
        x = begrenzt((int)(CN_ORT(m)[0] * b / CN_GROESSE(o)[0]), b);
        y = begrenzt((int)(CN_ORT(m)[1] * h / CN_GROESSE(o)[1]), h);
        SetCursorPos(z.schirm.left + z.sicht.left + x, z.schirm.top + z.sicht.top + y);
        cn.gefuehrt_kennt = GetCursorPos(&cn.gefuehrt);
    }
}

static void codename_einbauen(void *d3d)
{
    if (!ist_codename()) return;
    cn_schirm_schuetzen();
    cn_zeichner_einbauen();
    cn_mithoeren();
    cn_menue_einbauen((BYTE *)GetModuleHandleA("HitmanDlc.dlc"));
    methode_tauschen(d3d, D3D_GetAdapterModeCount, cn_GetAdapterModeCount, FALSE);
    methode_tauschen(d3d, D3D_EnumAdapterModes, cn_EnumAdapterModes, FALSE);
}
