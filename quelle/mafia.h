#define MF_TABELLE 0x9D500
#define MF_KAMERA 0x9B6D0
#define MF_RECHNEN 0xB400
#define MF_MENUE (*(DWORD *)0x6BD890)
#define MF_ZEIGER ((const LONG *)0x6BD8A0)
#define MF_SPIELT 0x5BE7A7

#define MF_BLICK(k) (*(float *)((k) + 0x140))
#define MF_BLICK_FERN(k) (*(float *)((k) + 0x14C))
#define MF_FORM(k) (*(float *)((k) + 0x158))
#define MF_FLACH(k) (*((k) + 0x15C))

typedef DWORD (WINAPI *MfEins_t)(void *);
typedef DWORD (WINAPI *MfZwei_t)(BYTE *, DWORD);
typedef DWORD (WINAPI *MfDrei_t)(BYTE *, float, float);
typedef DWORD (WINAPI *MfMalen_t)(void *, DWORD, DWORD, const void *, DWORD);
typedef DWORD (WINAPI *MfMalenListe_t)(void *, DWORD, DWORD, const void *, DWORD, const void *, DWORD);
typedef DWORD (WINAPI *MfFilm_t)(void *, const int *);
typedef void (__attribute__((fastcall)) *MfRechnen_t)(BYTE *);
typedef DWORD (WINAPI *MfAnfangen_t)(void *, const DWORD *);

typedef struct { float x, y, z, rhw; DWORD farbe, glanz; float u, v; } MfEcke;

static struct {
    MfRechnen_t rechnen;
    MfEins_t einlesen;
    MfMalen_t malen;
    MfMalenListe_t malen_liste;
    MfZwei_t blick, blick_fern, zoom, flach, form;
    MfAnfangen_t anfangen;
    MfDrei_t weite, weite_fern;
    DWORD gespielt_um;
    BOOL gespielt;
} mf;

static BOOL mf_mit_patch(void)
{
    return GetModuleHandleA("Mafia.FusionFix.asi") != NULL;
}

static BYTE *mf_engine(void)
{
    static BYTE *dll;
    static int passt = -1;

    if (passt < 0) {
        BYTE *da = (BYTE *)GetModuleHandleA("LS3DF.dll"), *exe = (BYTE *)GetModuleHandleA(NULL);
        if (!da) return NULL;
        passt = exe == (BYTE *)0x400000 && ((IMAGE_NT_HEADERS *)(exe + ((IMAGE_DOS_HEADER *)exe)->e_lfanew))->FileHeader.TimeDateStamp == 0x72454562
            && ((IMAGE_NT_HEADERS *)(da + ((IMAGE_DOS_HEADER *)da)->e_lfanew))->FileHeader.TimeDateStamp == 0x3EF851B2
            && (mf_mit_patch() || (!memcmp(da + MF_RECHNEN, "\x8B\xD1\x53\x56\x57\x8D\x9A\xA4\x01\x00\x00", 11)
            && !memcmp((void *)0x5EBB32, "\x89\x35\x90\xD8\x6B\x00", 6) && !memcmp((void *)0x5EA90E, "\xA3\xA0\xD8\x6B\x00\x89\x1D\xA4\xD8\x6B\x00", 11)
            && !memcmp((void *)0x5BE7A1, "\xFF\x92\xDC\x00\x00\x00", 6)));
        if (passt) dll = da;
    }
    return dll;
}

static void mf_uebernehmen(D3DPRESENT_PARAMETERS *pp, HWND fenster)
{
    if (ist_mafia() && pp->Windowed && pp->BackBufferWidth && pp->BackBufferHeight && IsWindow(fenster)) pp->Windowed = FALSE;
}

static double mf_breiter(void)
{
    double form = z.aktiv && z.hoehe ? (double)z.breite / z.hoehe / (4.0 / 3) : 1;
    return form > 1.001 ? form : 1;
}

static double mf_tan(double x)
{
    double r;
    __asm__("fldl %1\n\tfptan\n\tfstp %%st(0)\n\tfstpl %0" : "=m"(r) : "m"(x));
    return r;
}

static double mf_atan(double x)
{
    double r;
    __asm__("fldl %1\n\tfld1\n\tfpatan\n\tfstpl %0" : "=m"(r) : "m"(x));
    return r;
}

static float mf_geweitet(float blick, double breiter)
{
    double halb = blick / 2;
    if (!(halb > 0.0001) || !(halb < 1.5)) return blick;
    halb = mf_atan(mf_tan(halb) * breiter) * 2;
    return (float)halb;
}

static void mf_weiten(BYTE *kamera)
{
    double breiter = mf_breiter();
    float blick = MF_BLICK(kamera), fern = MF_BLICK_FERN(kamera);

    if (breiter == 1 || MF_FLACH(kamera) || MF_FORM(kamera) < breiter * (4.0 / 3) * 0.99) return;
    MF_BLICK(kamera) = mf_geweitet(blick, breiter);
    MF_BLICK_FERN(kamera) = mf_geweitet(fern, breiter);
    mf.rechnen(kamera);
    MF_BLICK(kamera) = blick;
    MF_BLICK_FERN(kamera) = fern;
}

#define MF_KAMERAMETHODE(name) \
    static DWORD WINAPI mf_##name(BYTE *kamera, DWORD wert) \
    { \
        DWORD ergebnis = mf.name(kamera, wert); \
        mf_weiten(kamera); \
        return ergebnis; \
    }
MF_KAMERAMETHODE(blick)
MF_KAMERAMETHODE(blick_fern)
MF_KAMERAMETHODE(zoom)
MF_KAMERAMETHODE(flach)
MF_KAMERAMETHODE(form)

static DWORD WINAPI mf_weite(BYTE *kamera, float nah, float weit)
{
    DWORD ergebnis;
    if (WEITER && weit >= 100 && weit < 1300) weit = weit < 650 ? weit * 2 : 1300;
    ergebnis = mf.weite(kamera, nah, weit);
    mf_weiten(kamera);
    return ergebnis;
}

static DWORD WINAPI mf_weite_fern(BYTE *kamera, float nah, float weit)
{
    DWORD ergebnis = mf.weite_fern(kamera, nah, weit);
    mf_weiten(kamera);
    return ergebnis;
}

static MfEcke mf_ecken[4096];

static BOOL mf_vom_spiel(DWORD zurueck)
{
    return zurueck > 0x401000 && zurueck < 0x623000;
}

static int mf_anzahl(DWORD art, DWORD teile)
{
    switch (art) {
    case 1: return teile * 2;
    case 2: return teile + 1;
    case 3: return teile * 3;
    case 4: case 5: return teile + 2;
    }
    return teile;
}

static void mf_streifen(void *graph, const MfEcke *ecke, float links)
{
    MfEcke e[4];
    float x0, x1;
    int seite, i;

    for (seite = 0; seite < 2; seite++) {
        x0 = seite ? z.breite - links : 0;
        x1 = seite ? z.breite : links;
        for (i = 0; i < 4; i++) {
            e[i] = *ecke;
            e[i].x = i & 1 ? x1 : x0;
            e[i].y = i & 2 ? z.hoehe : 0;
            e[i].farbe &= 0xFF000000;
            e[i].glanz &= 0xFF000000;
        }
        mf.malen(graph, 5, 2, e, 1);
    }
}

static const void *mf_schmaler(void *graph, const MfEcke *ecken, int anzahl)
{
    double breiter = mf_breiter();
    float mitte = z.breite / 2.0f, mal, x0, x1, y0, y1, u0, u1;
    int i;

    if (breiter == 1 || anzahl < 1 || anzahl > ANZAHL(mf_ecken) || !ecken) return ecken;
    mal = (float)(1 / breiter);
    x0 = x1 = ecken[0].x;
    y0 = y1 = ecken[0].y;
    u0 = u1 = ecken[0].u;
    for (i = 1; i < anzahl; i++) {
        if (ecken[i].x < x0) x0 = ecken[i].x;
        if (ecken[i].x > x1) x1 = ecken[i].x;
        if (ecken[i].y < y0) y0 = ecken[i].y;
        if (ecken[i].y > y1) y1 = ecken[i].y;
        if (ecken[i].u < u0) u0 = ecken[i].u;
        if (ecken[i].u > u1) u1 = ecken[i].u;
    }
    if (anzahl <= 6 && x0 <= 1 && x1 >= z.breite - 2) {
        if (y0 > 1 || y1 < z.hoehe - 2 || u1 - u0 < 0.1f) return ecken;
        mf_streifen(graph, ecken, mitte - mitte * mal);
    }
    memcpy(mf_ecken, ecken, anzahl * sizeof(MfEcke));
    for (i = 0; i < anzahl; i++) mf_ecken[i].x = mitte + (ecken[i].x - mitte) * mal;
    return mf_ecken;
}

static DWORD WINAPI mf_malen(void *graph, DWORD art, DWORD teile, const void *ecken, DWORD was)
{
    DWORD zurueck = (DWORD)__builtin_return_address(0);
    if (was == 1 && mf_vom_spiel(zurueck)) ecken = mf_schmaler(graph, ecken, mf_anzahl(art, teile));
    return mf.malen(graph, art, teile, ecken, was);
}

static DWORD WINAPI mf_malen_liste(void *graph, DWORD art, DWORD anzahl, const void *liste, DWORD teile, const void *ecken, DWORD was)
{
    DWORD zurueck = (DWORD)__builtin_return_address(0);
    if (was == 1 && mf_vom_spiel(zurueck)) ecken = mf_schmaler(graph, ecken, anzahl);
    return mf.malen_liste(graph, art, anzahl, liste, teile, ecken, was);
}

static DWORD WINAPI mf_film(BYTE **film, const int *ort)
{
    int neu[4];
    double form;

    if (mf_breiter() > 1 && ort[3] > 0) {
        form = 4.0 / 3 * z.hoehe / ort[3];
        neu[2] = z.breite;
        neu[3] = z.hoehe;
        if (z.breite > z.hoehe * form) neu[2] = (int)(z.hoehe * form + 0.5);
        else neu[3] = (int)(z.breite / form + 0.5);
        neu[0] = (z.breite - neu[2]) / 2;
        neu[1] = (z.hoehe - neu[3]) / 2;
        ort = neu;
    }
    ((MfFilm_t)*(void **)(*film + 0x20))(film, ort);
    return (DWORD)*film;
}

static DWORD WINAPI mf_einlesen(void *graph)
{
    if ((DWORD)__builtin_return_address(0) == MF_SPIELT || (mf_mit_patch() && !MF_MENUE)) {
        mf.gespielt_um = GetTickCount();
        mf.gespielt = TRUE;
    }
    return mf.einlesen(graph);
}

static BOOL mf_im_menue(void)
{
    return mf_engine() && MF_MENUE;
}

static HRESULT WINAPI mf_GetDeviceState(void *dev, DWORD groesse, void *daten)
{
    typedef HRESULT (WINAPI *DiStand_t)(void *, DWORD, void *);
    static BYTE vorher[8];
    HRESULT hr = ((DiStand_t)original(dev, DI_GetDeviceState))(dev, groesse, daten);
    LONG *weg = (LONG *)daten;
    BYTE *knoepfe = (BYTE *)daten + 12;
    POINT p;
    RECT r;
    DWORD i;
    BOOL drin;

    if (FAILED(hr) || !daten || (groesse != 16 && groesse != 20) || !z.aktiv) return hr;
    if (mf_im_menue() || !mf.gespielt) {
        r = z.sicht;
        OffsetRect(&r, z.schirm.left, z.schirm.top);
        drin = !park.fenster && im_vordergrund() && GetCursorPos(&p) && PtInRect(&r, p);
        if (!drin || mf_im_menue()) weg[0] = weg[1] = 0;
        if (drin && mf_im_menue()) {
            zu_spiel(&p);
            p.x = (LONG)(z.breite / 2.0 + (p.x - z.breite / 2.0) * mf_breiter());
            p.x = begrenzt(p.x, z.breite);
            weg[0] = p.x - MF_ZEIGER[0];
            weg[1] = p.y - MF_ZEIGER[1];
        }
        if (!drin) {
            weg[2] = 0;
            for (i = 0; i < groesse - 12; i++) knoepfe[i] &= vorher[i];
        }
    }
    memcpy(vorher, knoepfe, groesse - 12);
    return hr;
}

static void maus_halten_mafia(void)
{
    if (!ist_mafia()) return;
    if (mf.gespielt && GetTickCount() - mf.gespielt_um > 500) mf.gespielt = FALSE;
    im_bild_halten(mf.gespielt && !mf_im_menue());
}

static BOOL mf_tauschen(BYTE *dll, int tabelle, int stelle, DWORD erwartet, void *neu, void **alt)
{
    void **platz = (void **)(dll + tabelle + stelle);
    if (*platz != dll + erwartet) return FALSE;
    *alt = *platz;
    zeiger_tauschen(platz, neu);
    return TRUE;
}

static DWORD WINAPI mf_anfangen(void *graph, const DWORD *angaben)
{
    DWORD unsere[14];
    if (!angaben) return mf.anfangen(graph, angaben);
    memcpy(unsere, angaben, sizeof(unsere));
    unsere[1] = 1;
    return mf.anfangen(graph, unsere);
}

static void mafia_beim_laden(void)
{
    BYTE *dll = ist_mafia() ? (BYTE *)GetModuleHandleA("LS3DF.dll") : NULL;
    if (dll && !mf.anfangen && ((IMAGE_NT_HEADERS *)(dll + ((IMAGE_DOS_HEADER *)dll)->e_lfanew))->FileHeader.TimeDateStamp == 0x3EF851B2)
        mf_tauschen(dll, MF_TABELLE, 0x60, 0x6E790, mf_anfangen, (void **)&mf.anfangen);
}

static void mafia_einbauen(void)
{
    static const BYTE stelle[] = { 0xFF, 0x51, 0x20, 0x8B, 0x45, 0x00 };
    static BOOL fertig;
    BYTE *dll, neu[6];

    if (fertig || !ist_mafia() || !(dll = mf_engine())) return;
    fertig = TRUE;
    mf_tauschen(dll, MF_TABELLE, 0xDC, 0x71E20, mf_einlesen, (void **)&mf.einlesen);
    if (mf_mit_patch()) return;
    mf.rechnen = (MfRechnen_t)(dll + MF_RECHNEN);
    mf_tauschen(dll, MF_KAMERA, 0x50, 0xB690, mf_blick, (void **)&mf.blick);
    mf_tauschen(dll, MF_KAMERA, 0x54, 0xB720, mf_blick_fern, (void **)&mf.blick_fern);
    mf_tauschen(dll, MF_KAMERA, 0x58, 0xB7B0, mf_weite, (void **)&mf.weite);
    mf_tauschen(dll, MF_KAMERA, 0x5C, 0xB840, mf_weite_fern, (void **)&mf.weite_fern);
    mf_tauschen(dll, MF_KAMERA, 0x60, 0xB8D0, mf_zoom, (void **)&mf.zoom);
    mf_tauschen(dll, MF_KAMERA, 0x64, 0xB930, mf_flach, (void **)&mf.flach);
    mf_tauschen(dll, MF_KAMERA, 0x68, 0xB950, mf_form, (void **)&mf.form);
    mf_tauschen(dll, MF_TABELLE, 0x58, 0x6D640, mf_malen, (void **)&mf.malen);
    mf_tauschen(dll, MF_TABELLE, 0x5C, 0x6D750, mf_malen_liste, (void **)&mf.malen_liste);
    if (!memcmp((void *)0x55D741, stelle, 6)) {
        neu[0] = 0xE8;
        *(DWORD *)(neu + 1) = (DWORD)mf_film - (0x55D741 + 5);
        neu[5] = 0x90;
        exe_schreiben((BYTE *)0x55D741, neu, 6);
    }
}