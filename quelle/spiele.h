static BOOL spiel_ist_in(const char *const *liste, int anzahl)
{
    char pfad[MAX_PATH], *name;
    int i = GetModuleFileNameA(NULL, pfad, sizeof(pfad));

    if (!i || i >= sizeof(pfad)) return FALSE;
    name = strrchr(pfad, '\\');
    name = name ? name + 1 : pfad;
    for (i = 0; i < anzahl; i++) if (!lstrcmpiA(name, liste[i])) return TRUE;
    return FALSE;
}

#define SPIELFRAGE(frage, liste) \
    static BOOL frage(void) \
    { \
        static int antwort = -1; \
        if (antwort < 0) antwort = spiel_ist_in(liste, ANZAHL(liste)); \
        return antwort; \
    }

#ifdef SPIEL_LEGO
static const char *const spiele_ohne_maus[] = {
    "LEGOLOTR.exe",
    "LEGOHobbit.exe",
};
SPIELFRAGE(spiel_ohne_maus, spiele_ohne_maus)

static const char *const spiele_mit_langer_suche[] = {
    "LEGOLOTR.exe",
    "LEGOHobbit.exe",
};

static const char *const spiele_mit_fester_bildform[] = {
    "LEGOHobbit.exe",
    "LEGOLOTR.exe",
};
#endif

#ifdef SPIEL_LEGOBATMAN
static const char *const spiele_wie_legobatman[] = {
    "Game.exe",
    "LEGOBatman.exe",
};
SPIELFRAGE(ist_legobatman, spiele_wie_legobatman)
#define spiel_ohne_maus ist_legobatman
#define spiele_mit_langer_suche spiele_wie_legobatman
#define spiel_hoechstens_60() (GRENZE && ist_legobatman())
#endif

#ifdef SPIEL_DARKSECTOR
static const char *const spiele_mit_netz[] = {
    "DS.exe",
};

SPIELFRAGE(ist_darksector, spiele_mit_netz)

static const char *const spiele_mit_breitbild[] = {
    "DS.exe",
};
#endif

#ifdef SPIEL_SPACEMARINE
static const char *const spiele_wie_spacemarine[] = {
    "SpaceMarine.exe",
};
SPIELFRAGE(ist_spacemarine, spiele_wie_spacemarine)
#endif

#ifdef SPIEL_RISEN1
static const char *const spiele_mit_seiten[] = {
    "Risen.exe",
};

static const char *const spiele_zu_leise[] = {
    "Risen.exe",
};

#ifndef _WIN64
static const char *const spiele_mit_smartheap[] = {
    "Risen.exe",
};
#endif
#endif

#ifdef SPIEL_RISEN2
static const char *const spiele_mit_schiefer_maus[] = {
    "risen2.exe",
};

static const char *const spiele_mit_grober_uhr[] = {
    "risen2.exe",
};
SPIELFRAGE(spiel_mit_grober_uhr, spiele_mit_grober_uhr)
#endif

#ifdef SPIEL_RISEN3
static const char *const spiele_mit_grobem_schlaf[] = {
    "Risen3.exe",
};

static const char *const spiele_mit_seitenzahl[] = {
    "Risen3.exe",
};
#endif

#ifdef SPIEL_METRO
static const char *const spiele_mit_umschalten[] = {
    "Metro2033.exe",
};
SPIELFRAGE(spiel_schaltet_selbst, spiele_mit_umschalten)
#endif

#ifdef SPIEL_ABSOLUTION
static const char *const spiele_wie_absolution[] = {
    "HMA.exe",
};
SPIELFRAGE(spiel_schaltet_selbst, spiele_wie_absolution)
#define spiel_ohne_fenstermeldungen spiel_schaltet_selbst
#endif

#ifdef MIT_DIRECT3D8
static const char *const spiele_mit_direct3d8[] = {
#if defined(SPIEL_SYBERIA2) || defined(SPIEL_MAFIA)
    "Game.exe",
#else
    "HitmanContracts.exe",
    "hitman2.exe",
#endif
};
SPIELFRAGE(spiel_mit_direct3d8, spiele_mit_direct3d8)
#endif

#ifdef SPIEL_CONTRACTS
static const char *const spiele_wie_contracts[] = {
    "HitmanContracts.exe",
};
SPIELFRAGE(ist_contracts, spiele_wie_contracts)
#endif

#ifdef SPIEL_HITMAN2
static const char *const spiele_wie_hitman2[] = {
    "hitman2.exe",
};
SPIELFRAGE(ist_hitman2, spiele_wie_hitman2)
#define spiel_hoechstens_60 ist_hitman2
#endif

#ifdef SPIEL_CODENAME
static const char *const spiele_wie_codename[] = {
    "Hitman.exe",
};
SPIELFRAGE(ist_codename, spiele_wie_codename)
#define spiel_hoechstens_60 ist_codename
#define spiel_ohne_fenstermeldungen ist_codename
#endif

#ifdef SPIEL_FEAR
static const char *const spiele_wie_fear[] = {
    "FEAR.exe",
    "FEARXP.exe",
    "FEARXP2.exe",
};
SPIELFRAGE(ist_fear, spiele_wie_fear)
#define spiel_hoechstens_60 ist_fear
#endif

#ifdef SPIEL_FALLOUT2
static const char *const spiele_wie_fallout2[] = {
    "fallout2.exe",
    "fallout2HR.exe",
};
SPIELFRAGE(ist_fallout2, spiele_wie_fallout2)
#endif

#ifdef SPIEL_FEAR2
static const char *const spiele_wie_fear2[] = {
    "FEAR2.exe",
};
SPIELFRAGE(ist_fear2, spiele_wie_fear2)
#endif

#ifdef SPIEL_MAFIA
static const char *const spiele_wie_mafia[] = {
    "Game.exe",
};
SPIELFRAGE(ist_mafia, spiele_wie_mafia)
#endif

#ifdef MIT_SYBERIA
static const char *const spiele_wie_syberia[] = {
    "Game.exe",
};
SPIELFRAGE(ist_syberia, spiele_wie_syberia)
#define spiel_hoechstens_60 ist_syberia
#define spiel_ohne_fenstermeldungen ist_syberia
#endif

#ifdef SPIEL_BLOODMONEY
static BOOL ist_blood_money(void)
{
    static const char *const namen[] = { "HitmanBloodMoney.exe", "testapp.exe" };
    static int antwort = -1;
    char pfad[MAX_PATH + 24], *ende;

    if (antwort < 0) {
        antwort = spiel_ist_in(namen, 1);
        if (!antwort && spiel_ist_in(namen + 1, 1)) {
            GetModuleFileNameA(NULL, pfad, MAX_PATH);
            ende = strrchr(pfad, '\\');
            if (ende) {
                strcpy(ende + 1, "HitmanBloodMoney.ini");
                antwort = GetFileAttributesA(pfad) != INVALID_FILE_ATTRIBUTES;
            }
        }
    }
    return antwort;
}
#define spiel_hoechstens_60 ist_blood_money
#endif

#ifdef SPIEL_BLOODMONEY
#define spiel_ohne_fenstermeldungen ist_blood_money
#elif defined(SPIEL_RISEN1) || defined(SPIEL_RISEN2) || defined(SPIEL_RISEN3)
static const char *const spiele_ohne_fenstermeldungen[] = {
    "risen2.exe",
    "Risen.exe",
    "Risen3.exe",
};
SPIELFRAGE(spiel_ohne_fenstermeldungen, spiele_ohne_fenstermeldungen)
#endif
