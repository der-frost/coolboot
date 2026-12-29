enum { FU_GetCategory = 7, FU_GetNumRecords = 15, FU_GetRecordByIndex = 16, FU_GetRecordParent = 17, FU_GetRecordName = 19, FU_GetNumAttributes = 23,
    FU_GetAttributeByIndex = 24, FU_GetAttributeParent = 25, FU_GetAttributeIndex = 26, FU_GetAttributeName = 27, FU_GetNumValues = 28,
    FU_GetAttributeType = 29, FU_GetInt32 = 31, FU_GetFloat = 32, FU_GetWString = 34, FU_GetVector2 = 35, FU_GetVector4 = 37 };

typedef DWORD (__attribute__((fastcall)) *FuEins_t)(void *, DWORD, const void *);
typedef DWORD (__attribute__((fastcall)) *FuZwei_t)(void *, DWORD, const void *, DWORD);
typedef DWORD (__attribute__((fastcall)) *FuDrei_t)(void *, DWORD, const void *, DWORD, DWORD);
typedef float (__attribute__((fastcall)) *FuZahl_t)(void *, DWORD, const void *, DWORD, float);
typedef float *(__attribute__((fastcall)) *FuVektor_t)(void *, DWORD, float *, const void *, DWORD, const float *);
typedef void *(*FuHolen_t)(void);

static const struct { const char *name; char nurtext, zahl, balken, klein; } fu_anzeigen[] = {
    { "HUDAmmo", 0, -1, 0 },
    { "HUDHealth", 0, 2, 0 },
    { "HUDArmor", 0, -1, 0 },
    { "HUDGrenade", 0, -1, 0 },
    { "HUDWeapon", 0, -1, 0 },
    { "HUDGrenadeList", 0, -1, 0 },
    { "HUDGear", 0, -1, 0 },
    { "HUDSwap", 0, -1, 0, 1 },
    { "HUDSlowMo2", 0, -1, 1 },
    { "HUDFlashlight", 0, -1, 1 },
    { "HUDDialogue", 0, -1, 0 },
    { "HUDActivateObject", 0, -1, 0 },
    { "HUDDecision", 0, -1, 0 },
    { "HUDSubtitle", 1, -1, 0, 1 },
    { "HUDGameMessage", 1, -1, 0, 1 },
    { "HUDCrosshair", 2, -1, 0, 1 },
    { "HUDTransmission", 1, -1, 0 },
    { "HUDPaused", 1, -1, 0 },
};

static FuHolen_t fu_original;
static const void *volatile fu_kategorie;

enum { FU_MARKER = 1000 };
static const char *const fu_markernamen[] = { "Interface/NavMarkerTypes", "Interface/NavMarkerLayouts", "Interface/Credits/LineLayout" };
static const void *volatile fu_marker[3];

static DWORD fu_eins(void *db, int stelle, const void *was)
{
    FuEins_t f = (FuEins_t)METHODE(db, stelle);
    return f(db, 0, was);
}

static DWORD fu_zwei(void *db, int stelle, const void *was, DWORD nummer)
{
    FuZwei_t f = (FuZwei_t)METHODE(db, stelle);
    return f(db, 0, was, nummer);
}

static float fu_faktor(int i)
{
    float b = z.breite / 1024.0f, h = z.hoehe / 768.0f;
    if (h < b) b = h;
    if (b < 1.0f) b = 1.0f;
    if (i == FU_MARKER || !fu_anzeigen[i].klein) return b;
    b = b * 1.4f;
    h = z.breite / 640.0f;
    if (h < b) b = h;
    h = z.hoehe / 480.0f;
    if (h < b) b = h;
    return b > 1.0f ? b : 1.0f;
}

static BOOL fu_schmal(int i)
{
    return !_stricmp(fu_anzeigen[i].name, "HUDGameMessage") && fear_ist_xp();
}

static float fu_runden(float wert) { return (float)(int)(wert < 0 ? wert - 0.5f : wert + 0.5f); }

static int fu_welche(void *db, const void *eintrag, const char **name)
{
    const void *satz, *kategorie;
    const char *anzeige;
    int i;

    if (!eintrag) return -1;
    satz = (const void *)fu_eins(db, FU_GetAttributeParent, eintrag);
    if (!satz) return -1;
    kategorie = (const void *)fu_eins(db, FU_GetRecordParent, satz);
    if (!kategorie || (kategorie != fu_kategorie && kategorie != fu_marker[0] && kategorie != fu_marker[1] && kategorie != fu_marker[2])) return -1;
    anzeige = (const char *)fu_eins(db, FU_GetRecordName, satz);
    *name = (const char *)fu_eins(db, FU_GetAttributeName, eintrag);
    if (!anzeige || !*name) return -1;
    if (kategorie != fu_kategorie) return kategorie == fu_marker[2] || _strnicmp(anzeige, "Team", 4) ? FU_MARKER : -1;
    for (i = 0; i < ANZAHL(fu_anzeigen); i++) if (!_stricmp(anzeige, fu_anzeigen[i].name)) return i;
    return -1;
}

static DWORD __attribute__((fastcall)) fu_GetInt32(void *db, DWORD leer, const void *eintrag, DWORD nummer, DWORD sonst)
{
    FuDrei_t alt = (FuDrei_t)original(db, FU_GetInt32);
    int wert = alt(db, 0, eintrag, nummer, sonst);
    const char *name;
    int i = fu_welche(db, eintrag, &name);

    if (i < 0 || wert <= 0) return wert;
    if (i == FU_MARKER) return _stricmp(name, "Text Size") && _stricmp(name, "TextSize") ? wert : (int)fu_runden(wert * fu_faktor(i));
    if (_stricmp(name, "TextSize") && (_stricmp(name, "AdditionalInt") || ((int)nummer != fu_anzeigen[i].zahl && (nummer || !fu_schmal(i))))) return wert;
    return (int)fu_runden(wert * fu_faktor(i));
}

static float __attribute__((fastcall)) fu_GetFloat(void *db, DWORD leer, const void *eintrag, DWORD nummer, float sonst)
{
    FuZahl_t alt = (FuZahl_t)original(db, FU_GetFloat);
    float wert = alt(db, 0, eintrag, nummer, sonst);
    const char *name;
    int i = fu_welche(db, eintrag, &name);
    if (i < 0 || i == FU_MARKER || !fu_anzeigen[i].balken || nummer || _stricmp(name, "AdditionalFloat")) return wert;
    return wert * fu_faktor(i);
}

static float *__attribute__((fastcall)) fu_GetVector2(void *db, DWORD leer, float *ziel, const void *eintrag, DWORD nummer, const float *sonst)
{
    FuVektor_t alt = (FuVektor_t)original(db, FU_GetVector2);
    float *wert = alt(db, 0, ziel, eintrag, nummer, sonst), f;
    const char *name;
    int i = fu_welche(db, eintrag, &name);

    if (i < 0) return wert;
    if (i == FU_MARKER) {
        if (_stricmp(name, "Text Offset") && _stricmp(name, "Range Offset") && _stricmp(name, "Icon Offset") && _stricmp(name, "Icon Size") && _stricmp(name, "Arrow Size")) return wert;
    }
    else {
        if (fu_anzeigen[i].nurtext == 1 || (fu_anzeigen[i].nurtext && _stricmp(name, "TextOffset"))) return wert;
        if (_stricmp(name, "TextOffset") && _stricmp(name, "IconOffset") && _stricmp(name, "IconSize") && _stricmp(name, "AdditionalPoint")) return wert;
    }
    f = fu_faktor(i);
    wert[0] = fu_runden(wert[0] * f);
    wert[1] = fu_runden(wert[1] * f);
    return wert;
}

static float *__attribute__((fastcall)) fu_GetVector4(void *db, DWORD leer, float *ziel, const void *eintrag, DWORD nummer, const float *sonst)
{
    FuVektor_t alt = (FuVektor_t)original(db, FU_GetVector4);
    float *wert = alt(db, 0, ziel, eintrag, nummer, sonst), f;
    const char *name, *ende;
    int i = fu_welche(db, eintrag, &name), k;

    if (i < 0 || i == FU_MARKER || fu_anzeigen[i].nurtext) return wert;
    ende = strrchr(name, '.');
    if (_stricmp(name, "AdditionalRect") && _stricmp(ende ? ende + 1 : name, "ImageRect")) return wert;
    f = fu_faktor(i);
    for (k = 0; k < 4; k++) wert[k] = fu_runden(wert[k] * f);
    return wert;
}

static BOOL fu_passt(void *db, const void *kategorie)
{
    const void *satz, *eintrag;
    const char *name;
    DWORD anzahl = fu_eins(db, FU_GetNumRecords, kategorie), art;

    if (!anzahl || anzahl > 4096) return FALSE;
    satz = (const void *)fu_zwei(db, FU_GetRecordByIndex, kategorie, anzahl - 1);
    if (!satz || (const void *)fu_eins(db, FU_GetRecordParent, satz) != kategorie) return FALSE;
    anzahl = fu_eins(db, FU_GetNumAttributes, satz);
    if (!anzahl || anzahl > 4096) return FALSE;
    eintrag = (const void *)fu_zwei(db, FU_GetAttributeByIndex, satz, anzahl - 1);
    if (!eintrag || (const void *)fu_eins(db, FU_GetAttributeParent, eintrag) != satz) return FALSE;
    if (fu_eins(db, FU_GetAttributeIndex, eintrag) != anzahl - 1) return FALSE;
    name = (const char *)fu_eins(db, FU_GetAttributeName, eintrag);
    if (!name || IsBadStringPtrA(name, 256) || *name < 'A' || *name > 'z') return FALSE;
    art = fu_eins(db, FU_GetAttributeType, eintrag);
    return fu_eins(db, FU_GetNumValues, eintrag) < 4096 && art >= 1 && art <= 10;
}

static DWORD __attribute__((fastcall)) fu_GetWString(void *db, DWORD leer, const void *eintrag, DWORD nummer, DWORD sonst)
{
    static WCHAR ohne[4][64];
    static int platz;
    FuDrei_t alt = (FuDrei_t)original(db, FU_GetWString);
    DWORD ist = alt(db, 0, eintrag, nummer, sonst);
    const WCHAR *text = (const WCHAR *)ist, *ende;
    const char *name;
    WCHAR *ziel;
    int lang;

    if (!eintrag || !text) return ist;
    lang = wcslen(text);
    if (lang < 8 || lang >= 64) return ist;
    ende = text + lang - 7;
    if (wcsncmp(ende, L" (0x", 4) || !iswxdigit(ende[4]) || !iswxdigit(ende[5]) || ende[6] != ')') return ist;
    name = (const char *)fu_eins(db, FU_GetAttributeName, eintrag);
    if (!name || _stricmp(name, "Bindings.0.Object")) return ist;
    ziel = ohne[platz++ & 3];
    memcpy(ziel, text, (lang - 7) * sizeof(WCHAR));
    ziel[lang - 7] = 0;
    return (DWORD)ziel;
}

static DWORD __attribute__((fastcall)) fu_GetCategory(void *db, DWORD leer, const void *datei, const char *name)
{
    static BOOL geprueft;
    BOOL tasten;
    int marker;
    FuZwei_t alt = (FuZwei_t)original(db, FU_GetCategory);
    DWORD kategorie = alt(db, 0, datei, (DWORD)name);

    if (!kategorie || !name) return kategorie;
    tasten = !_stricmp(name, "Bindings");
    for (marker = ANZAHL(fu_markernamen) - 1; marker >= 0 && _stricmp(name, fu_markernamen[marker]); marker--);
    if (!tasten && (!GROESSER || (marker < 0 && _stricmp(name, "Interface/HUD")))) return kategorie;
    if (!geprueft) geprueft = fu_passt(db, (const void *)kategorie);
    if (!geprueft) return kategorie;
    if (tasten) {
        methode_tauschen(db, FU_GetWString, fu_GetWString, FALSE);
        return kategorie;
    }
    if (marker < 0) fu_kategorie = (const void *)kategorie;
    else fu_marker[marker] = (const void *)kategorie;
    methode_tauschen(db, FU_GetInt32, fu_GetInt32, FALSE);
    methode_tauschen(db, FU_GetFloat, fu_GetFloat, FALSE);
    methode_tauschen(db, FU_GetVector2, fu_GetVector2, FALSE);
    methode_tauschen(db, FU_GetVector4, fu_GetVector4, FALSE);
    return kategorie;
}

static void *fu_GetIDatabaseMgr(void)
{
    void *db = fu_original();
    if (db) methode_tauschen(db, FU_GetCategory, fu_GetCategory, FALSE);
    return db;
}

static void fu_verzeichnis(BYTE *dll)
{
    IMAGE_NT_HEADERS *kopf;
    IMAGE_EXPORT_DIRECTORY *v;
    DWORD ort, i, *namen, *orte;
    WORD *nummern;

    if (!dll) return;
    kopf = (IMAGE_NT_HEADERS *)(dll + ((IMAGE_DOS_HEADER *)dll)->e_lfanew);
    ort = kopf->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].VirtualAddress;
    if (!ort) return;
    v = (IMAGE_EXPORT_DIRECTORY *)(dll + ort);
    namen = (DWORD *)(dll + v->AddressOfNames);
    orte = (DWORD *)(dll + v->AddressOfFunctions);
    nummern = (WORD *)(dll + v->AddressOfNameOrdinals);
    for (i = 0; i < v->NumberOfNames; i++) {
        DWORD *platz = &orte[nummern[i]], neu = (DWORD)fu_GetIDatabaseMgr - (DWORD)dll;
        if (strcmp((char *)(dll + namen[i]), "GetIDatabaseMgr")) continue;
        if (*platz == neu) return;
        fu_original = (FuHolen_t)(dll + *platz);
        zeiger_tauschen((void **)platz, (void *)neu);
        return;
    }
}

typedef struct { USHORT laenge, platz; WCHAR *text; } FuText;
typedef struct { ULONG leer; const FuText *pfad, *name; BYTE *dll; ULONG groesse; } FuGeladen;

static void CALLBACK fu_geladen(ULONG grund, const FuGeladen *was, void *leer)
{
    static const WCHAR name[] = L"GameDatabase.dll";
    if (grund == 1 && was->name->laenge == sizeof(name) - 2 && !_wcsnicmp(was->name->text, name, ANZAHL(name) - 1)) fu_verzeichnis(was->dll);
    if (grund == 1 && was->name->laenge > 8 && !_wcsnicmp(was->name->text + was->name->laenge / 2 - 4, L".tmp", 4) && fear_ist_xp()) fear_breitbild(was->dll, was->groesse);
}

static void fear_anzeigen(void)
{
    typedef LONG (WINAPI *Anmelden_t)(ULONG, void *, void *, void **);
    static void *marke;
    Anmelden_t anmelden;

    anmelden = (Anmelden_t)GetProcAddress(GetModuleHandleA("ntdll.dll"), "LdrRegisterDllNotification");
    if (!marke && anmelden) anmelden(0, fu_geladen, NULL, &marke);
    fu_verzeichnis((BYTE *)GetModuleHandleA("GameDatabase.dll"));
}
