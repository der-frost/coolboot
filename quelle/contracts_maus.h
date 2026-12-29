#define ZEIGER_BEWEGEN 0x4B7820
#define ZEIGER_ZEIGEN 0x4B78E0
#define SPIEL_SYS (*(BYTE **)0x79457C)
#define DIREKTE_MAUS (SPIEL_SYS[0x6B])

typedef DWORD (__attribute__((fastcall)) *Zeiger_t)(BYTE *, DWORD);
typedef DWORD (__attribute__((fastcall)) *Zeigen_t)(BYTE *, DWORD, DWORD);

static BOOL pad_an, pad_gewechselt;

static struct {
    void *alt;
    BOOL war_menue;
    int ohne_zeiger;
    DWORD zeiger_um, gefragt_um;
    POINT mitte;
    BOOL mitte_kennt;
    POINT zuletzt, rest;
    BOOL zuletzt_kennt;
} cm;

static BOOL contracts_spielt(void)
{
    DWORD jetzt = GetTickCount();
    return !pad_an && cm.war_menue && cm.ohne_zeiger >= 3 && jetzt - cm.zeiger_um >= 300 && (DIREKTE_MAUS || jetzt - cm.gefragt_um < 1000);
}

static DWORD __attribute__((fastcall)) neu_zeiger(BYTE *ui, DWORD leer)
{
    static POINT zuletzt = { -32000, -32000 };
    float *ort = (float *)(ui + 0x5C);
    int links = z.schirm.left + z.sicht.left, oben = z.schirm.top + z.sicht.top;
    int b = z.sicht.right - z.sicht.left, h = z.sicht.bottom - z.sicht.top;
    POINT da;

    cm.war_menue = TRUE;
    cm.ohne_zeiger = 0;
    cm.zeiger_um = GetTickCount();
    memcpy(ui + 0x64, SPIEL_SYS + 0x7F1, 8);

    if (pad_gewechselt) {
        pad_gewechselt = FALSE;
        ((Zeigen_t)ZEIGER_ZEIGEN)(ui, 0, !pad_an);
    }
    if (pad_an) im_bild_halten(FALSE);
    else if (z.aktiv && !park.fenster && im_vordergrund()) {
        if (maus_haelt) {
            zuletzt.x = links + begrenzt(ort[0] * b / z.breite, b);
            zuletzt.y = oben + begrenzt(ort[1] * h / z.hoehe, h);
            im_bild_halten(FALSE);
            SetCursorPos(zuletzt.x, zuletzt.y);
        }
        else if (GetCursorPos(&da) && (da.x != zuletzt.x || da.y != zuletzt.y) && da.x >= links && da.x < links + b && da.y >= oben && da.y < oben + h) {
            zuletzt = da;
            ort[0] = (da.x - links + 0.5f) * z.breite / b;
            ort[1] = (da.y - oben + 0.5f) * z.hoehe / h;
            ui[0x5E6] = 1;
        }
    }
    return ((Zeiger_t)cm.alt)(ui, leer);
}

static BOOL contracts_maus_lesen(POINT *p)
{
    int b = z.sicht.right - z.sicht.left, h = z.sicht.bottom - z.sicht.top;
    BOOL vorn, kennt = cm.zuletzt_kennt;
    POINT da, weg;

    if (!cm.alt || !z.aktiv) return FALSE;
    vorn = !park.fenster && im_vordergrund();
    cm.gefragt_um = GetTickCount();
    cm.ohne_zeiger = vorn ? cm.ohne_zeiger + 1 : 0;
    cm.zuletzt_kennt = FALSE;
    if (park.fenster || maus_haelt) return FALSE;

    if (!cm.mitte_kennt) {
        cm.mitte.x = z.breite / 2;
        cm.mitte.y = z.hoehe / 2;
    }
    *p = cm.mitte;
    if (!vorn || !GetCursorPos(&da)) return TRUE;
    if (kennt) {
        cm.rest.x += (da.x - cm.zuletzt.x) * z.breite;
        cm.rest.y += (da.y - cm.zuletzt.y) * z.hoehe;
        weg.x = cm.rest.x / b;
        weg.y = cm.rest.y / h;
        cm.rest.x -= weg.x * b;
        cm.rest.y -= weg.y * h;
        p->x += weg.x;
        p->y += weg.y;
    }
    else cm.rest.x = cm.rest.y = 0;
    cm.zuletzt = da;
    cm.zuletzt_kennt = TRUE;
    return TRUE;
}

static BOOL contracts_maus_setzen(int x, int y)
{
    if (!cm.alt) return FALSE;
    cm.mitte.x = x;
    cm.mitte.y = y;
    cm.mitte_kennt = TRUE;
    return !park.fenster && !maus_haelt;
}

static BOOL contracts_zeiger(void)
{
    RECT bild = z.sicht;
    POINT p;

    if (!ist_contracts()) return FALSE;
    OffsetRect(&bild, z.schirm.left, z.schirm.top);
    SetCursor(im_vordergrund() && GetCursorPos(&p) && PtInRect(&bild, p) ? NULL : LoadCursorA(NULL, (LPCSTR)IDC_ARROW));
    return TRUE;
}

static void maus_halten_contracts(void)
{
    BOOL hielt = maus_haelt;
    if (!cm.alt) return;
    if (DIREKTE_MAUS && im_vordergrund()) cm.ohne_zeiger++;
    im_bild_halten(contracts_spielt());
    if (maus_haelt && !hielt && cm.mitte_kennt) neu_SetCursorPos(cm.mitte.x, cm.mitte.y);
}

static void contracts_maus_einbauen(void)
{
    if (cm.alt || !ist_contracts() || !steht_da(ZEIGER_BEWEGEN, "\xA1\x7C\x45\x79\x00\xD9\x80\xF1\x07\x00\x00", 11)) return;
    cm.alt = funktion_umlenken(ZEIGER_BEWEGEN, "\xA1\x7C\x45\x79\x00", 5, neu_zeiger);
}
