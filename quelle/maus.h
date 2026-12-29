#define RISEN_KAMERA  0xFBA798
#define RISEN_TABELLE 0xB40640
#define RISEN_DREHEN  0x4FD2F0
#define RISEN_EINGABE          0xFAE5F0
#define RISEN_EINGABE_TABELLE  0xB04E58
#define RISEN_ACHSE            0x410EB0

typedef struct { int art, quelle, x; float wert; } RisenBewegung;
typedef int (__attribute__((fastcall)) *RisenDrehen_t)(BYTE *kamera, int leer, RisenBewegung *b);
typedef int (__attribute__((fastcall)) *RisenAchse_t)(BYTE *eingabe, int leer, int aktion, float wert, int geraet);

static BOOL maus_zuletzt;
static volatile LONG maus_gedreht;

static void maus_blick(const BYTE *kamera, DWORD *blick)
{
    memcpy(blick, kamera + 0x290, 8);
    memcpy(blick + 2, kamera + 0x2C8, 8);
}

static int __attribute__((fastcall)) maus_achse(BYTE *eingabe, int leer, int aktion, float wert, int geraet)
{
    if ((aktion == 0x4B || aktion == 0x4C) && wert != 0) maus_zuletzt = !geraet;
    return ((RisenAchse_t)RISEN_ACHSE)(eingabe, leer, aktion, wert, geraet);
}

static int __attribute__((fastcall)) maus_drehen(BYTE *kamera, int leer, RisenBewegung *b)
{
    RisenDrehen_t weiter = (RisenDrehen_t)RISEN_DREHEN;
    DWORD vorher[4], nachher[4];
    float wert = b->wert;
    BOOL maus = b->quelle == 4 && maus_zuletzt;
    int ergebnis;

    if (b->art < 5 || b->art > 8) return weiter(kamera, leer, b);
    maus_blick(kamera, vorher);
    if (maus && b->art >= 7 && !kamera[0x30]) b->wert = wert * (2.5f * 0.2f / 0.075f);
    ergebnis = weiter(kamera, leer, b);
    b->wert = wert;
    maus_blick(kamera, nachher);
    if (memcmp(vorher, nachher, sizeof(vorher))) maus_gedreht = maus ? 1 : -1;
    return ergebnis;
}

static void maus_richten(void)
{
    static int passt = -1;
    static DWORD tabelle[3], eingabe[9];
    BYTE *exe = (BYTE *)GetModuleHandleA(NULL);

    if (passt < 0) {
        passt = spiel_ist_in(spiele_mit_schiefer_maus, ANZAHL(spiele_mit_schiefer_maus)) && exe == (BYTE *)0x400000
             && ((IMAGE_NT_HEADERS *)(exe + ((IMAGE_DOS_HEADER *)exe)->e_lfanew))->OptionalHeader.SizeOfImage > RISEN_KAMERA + 0x300 - 0x400000
             && *(DWORD *)RISEN_TABELLE == RISEN_DREHEN && !memcmp((void *)RISEN_DREHEN, "\x57\x8B\xF9\xE8", 4)
             && ((DWORD *)RISEN_EINGABE_TABELLE)[3] == RISEN_ACHSE && !memcmp((void *)RISEN_ACHSE, "\x8B\x44\x24\x04\x83\xF8\x4A", 7);
        if (passt) {
            memcpy(tabelle, (void *)(RISEN_TABELLE - 4), sizeof(tabelle));
            tabelle[1] = (DWORD)maus_drehen;
            memcpy(eingabe, (void *)(RISEN_EINGABE_TABELLE - 4), sizeof(eingabe));
            eingabe[4] = (DWORD)maus_achse;
        }
    }
    if (passt && *(DWORD *)RISEN_EINGABE == RISEN_EINGABE_TABELLE) *(DWORD *)RISEN_EINGABE = (DWORD)&eingabe[1];
    if (passt && *(DWORD *)RISEN_KAMERA == RISEN_TABELLE) *(DWORD *)RISEN_KAMERA = (DWORD)&tabelle[1];
}

static void maus_halten_zwei(void)
{
    static BOOL umsehen, haelt, ohne_kamera;
    static DWORD bewegt_um, gehalten_um;
    static POINT ort;
    static RECT gehalten;
    DWORD jetzt = GetTickCount();
    LONG gedreht = maus_gedreht;
    POINT p;
    RECT r;

    maus_gedreht = 0;
    if (gedreht > 0) {
        umsehen = TRUE;
        ohne_kamera = FALSE;
        GetCursorPos(&ort);
    }
    if (!umsehen) return;
    if (!ohne_kamera && GetCursorPos(&p) && (p.x != ort.x || p.y != ort.y)) {
        ohne_kamera = TRUE;
        bewegt_um = jetzt;
    }
    if (gedreht < 0 || (ohne_kamera && jetzt - bewegt_um > 300) || !z.aktiv || park.fenster || !im_vordergrund()) {
        umsehen = FALSE;
        if (haelt && GetClipCursor(&r) && EqualRect(&r, &gehalten)) ClipCursor(NULL);
        haelt = FALSE;
        return;
    }
    if (haelt && jetzt - gehalten_um < 100) return;
    r = z.sicht;
    OffsetRect(&r, z.schirm.left, z.schirm.top);
    if (ClipCursor(&r) && GetClipCursor(&gehalten)) {
        if (!haelt) GetCursorPos(&ort);
        haelt = TRUE;
    }
    gehalten_um = jetzt;
}
