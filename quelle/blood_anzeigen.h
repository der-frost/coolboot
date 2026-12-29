#define BA_ZEILEN 675
#define BA_GENUG 800

static struct { DWORD annehmen, liste, schreiben; } ba;
static BmGroesse ba_kopie[64], *ba_echte;

static void ba_rechnen(int b, int h)
{
    wahl.gb = wahl.kb = b;
    wahl.gh = wahl.kh = h;
    if (h <= BA_GENUG || MulDiv(b, BA_ZEILEN - 1, h) < 800) return;
    wahl.kh = gr.kh == BA_ZEILEN && (gr.gb != b || gr.gh != h) ? BA_ZEILEN - 1 : BA_ZEILEN;
    wahl.kb = MulDiv(b, wahl.kh, h);
}

static DWORD __attribute__((fastcall)) ba_annehmen(BYTE *werk, DWORD leer, const BmGroesse *wunsch)
{
    BmGroesse neu;
    if (wunsch >= ba_kopie && wunsch < ba_kopie + ANZAHL(ba_kopie)) wunsch = ba_echte + (wunsch - ba_kopie);
    neu = *wunsch;
    ba_rechnen(neu.breite, neu.hoehe);
    if (neu.breite == gr.gb && neu.hoehe == gr.gh) {
        wahl.kb = gr.kb;
        wahl.kh = gr.kh;
    }
    neu.breite = wahl.kb;
    neu.hoehe = wahl.kh;
    return ((PadRuf1_t)ba.annehmen)(werk, leer, (DWORD)&neu);
}

static DWORD __attribute__((fastcall)) ba_liste(BYTE *werk, DWORD leer)
{
    const BYTE *von = __builtin_return_address(0);
    BmGroesse *echte = (BmGroesse *)((PadRuf0_t)ba.liste)(werk, leer);
    int i;

    if (gr.kb == gr.gb || !echte) return (DWORD)echte;
    if (!h2_passt(von, "8B 08 3B CF 74 2E 8B D0 3B CD") && !h2_passt(von, "8B 0D ? ? ? ? 8B 91 84 00 00 00")) return (DWORD)echte;
    ba_echte = echte;
    for (i = 0; i < ANZAHL(ba_kopie) - 1 && echte[i].breite; i++) {
        ba_kopie[i] = echte[i];
        if (echte[i].breite != gr.gb || echte[i].hoehe != gr.gh) continue;
        ba_kopie[i].breite = gr.kb;
        ba_kopie[i].hoehe = gr.kh;
    }
    memset(&ba_kopie[i], 0, sizeof(ba_kopie[i]));
    return (DWORD)ba_kopie;
}

static DWORD __attribute__((fastcall)) ba_schreiben(BYTE *sys, DWORD leer)
{
    int *g = (int *)(sys + 0x84), b = g[0], h = g[1];
    DWORD ergebnis;
    if (b == wahl.kb && h == wahl.kh) { g[0] = wahl.gb; g[1] = wahl.gh; }
    else if (b == gr.kb && h == gr.kh) { g[0] = gr.gb; g[1] = gr.gh; }
    ergebnis = ((PadRuf0_t)ba.schreiben)(sys, leer);
    g[0] = b;
    g[1] = h;
    return ergebnis;
}

static void blood_anzeigen_einbauen(void)
{
    BYTE *annehmen, *schreiben, *sys, *werk;
    DWORD *tabelle, *schreiben_ort, neu;
    int *g, *abschrift, *seine;

    if (!GROESSER || gr.kb || !ist_blood_money()) return;
    annehmen = h2_suchen("53 56 8B 35 ? ? ? ? 8B 96 84 00 00 00 57 8B 7C 24 10 8B 07 32 DB 3B D0");
    schreiben = h2_suchen("81 EC A4 01 00 00 56 8B F1 8A 46 7A 84 C0 74 0A B0 01 5E 81 C4 A4 01 00 00 C3 8D 8E");
    schreiben_ort = schreiben ? (DWORD *)h2_zahl_suchen((DWORD)schreiben) : NULL;
    if (!annehmen || !schreiben_ort) return;
    sys = **(BYTE ***)(annehmen + 4);
    if (IsBadReadPtr(sys, 0x980)) return;
    werk = *(BYTE **)(sys + 0x97C);
    if (IsBadReadPtr(werk, 0x2C4) || IsBadReadPtr(*(DWORD **)werk, 0x168)) return;
    tabelle = *(DWORD **)werk;
    if (tabelle[0x160 / 4] != (DWORD)annehmen || !h2_passt((BYTE *)tabelle[0x164 / 4], "8D 81 80 13 00 00 C3") || !h2_passt((BYTE *)tabelle[0xB8 / 4], "8B 81 BC 02 00 00 C3")) return;
    g = (int *)(sys + 0x84);
    abschrift = (int *)(sys + 0x94);
    seine = (int *)(werk + 0x2BC);
    if (!sys[0x72] || g[0] < 640 || g[1] < 480 || memcmp(g, abschrift, 8) || memcmp(g, seine, 8)) return;

    ba.annehmen = tabelle[0x160 / 4];
    ba.liste = tabelle[0x164 / 4];
    ba.schreiben = (DWORD)schreiben;
    neu = (DWORD)ba_schreiben;
    if (!exe_schreiben((BYTE *)schreiben_ort, &neu, 4)) return;
    neu = (DWORD)ba_annehmen;
    if (!exe_schreiben((BYTE *)&tabelle[0x160 / 4], &neu, 4)) return;
    neu = (DWORD)ba_liste;
    if (!exe_schreiben((BYTE *)&tabelle[0x164 / 4], &neu, 4)) return;
    ba_rechnen(g[0], g[1]);
    wahl_gilt();
    g[0] = abschrift[0] = seine[0] = gr.kb;
    g[1] = abschrift[1] = seine[1] = gr.kh;
    bb_einbauen();
    gs_einbauen();
}
