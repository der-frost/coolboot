#define RISEN3_KAMERA  (risen3_exe + 0x1027190)
#define RISEN3_ZIEL    (risen3_exe + 0x1027348)
#define RISEN3_TABELLE (risen3_exe + 0xA52460)
#define RISEN3_DREHEN  (risen3_exe + 0x46A4C0)
#define RISEN3_FRAGE   (risen3_exe + 0x1CF810)
#define RISEN3_SEITE   (risen3_exe + 0xBE49CC)
#define RISEN3_SPERRE  (risen3_exe + 0xBE49C9)

typedef struct { int art, quelle, x; float wert; } Risen3Bewegung;
typedef int (*Risen3Drehen_t)(void *kamera, Risen3Bewegung *b);

static BYTE *risen3_exe;
static BOOL risen3_da;
static volatile LONG risen3_maus;

static BOOL risen3_spielt(void)
{
    return !*(volatile int *)RISEN3_SEITE && !*(volatile BYTE *)RISEN3_SPERRE && *(void *volatile *)RISEN3_ZIEL;
}

static int risen3_drehen(void *kamera, Risen3Bewegung *b)
{
    int art = b->art > 50 ? b->art - 50 : b->art;
    if (art >= 5 && art <= 8 && b->wert != 0 && risen3_spielt()) risen3_maus = b->quelle == 4;
    return ((Risen3Drehen_t)RISEN3_DREHEN)(kamera, b);
}

static void maus_richten(void)
{
    static int spiel = -1;
    static void *tabelle[3];

    if (spiel < 0) {
        risen3_exe = (BYTE *)GetModuleHandleA(NULL);
        spiel = spiel_ist_in(spiele_mit_seitenzahl, ANZAHL(spiele_mit_seitenzahl))
             && ((IMAGE_NT_HEADERS *)(risen3_exe + ((IMAGE_DOS_HEADER *)risen3_exe)->e_lfanew))->OptionalHeader.SizeOfImage > 0x1027348 + 8;
    }
    if (!spiel || *(BYTE **)RISEN3_KAMERA != RISEN3_TABELLE || *(BYTE **)RISEN3_TABELLE != RISEN3_DREHEN
        || memcmp(RISEN3_DREHEN, "\x48\x89\x5C\x24\x20\x57\x48\x83\xEC\x50\x48\x8B\xDA\x48\x8B\xF9", 16)
        || memcmp(RISEN3_FRAGE, "\x8B\x05\xB6\x51\xA1\x00\x80\x3D\xAC\x51\xA1\x00\x00", 13)) return;
    memcpy(tabelle, RISEN3_TABELLE - 8, sizeof(tabelle));
    tabelle[1] = risen3_drehen;
    *(void **)RISEN3_KAMERA = &tabelle[1];
    risen3_da = TRUE;
}

static void maus_halten_drei(void)
{
    if (risen3_da) im_bild_halten(risen3_maus && risen3_spielt());
}
