static float *batman_blenden(const BYTE *p)
{
    if (p[0] != 0xD9 || p[1] != 0x05 || p[6] != 0xDD || p[7] != 0x05 || memcmp(p + 12, "\xD8\xC1\xD8\xC1\xD9\x05", 6)) return NULL;
    return *(float **)(p + 2);
}

static void batman_logo_weg(void)
{
    static const char szene[] = "cut\\ident\\batident.cu2";
    static const float vorher = 0.3f, nachher = -10.0f;
    static BOOL logo_fertig, texte_fertig;
    BYTE *exe = (BYTE *)GetModuleHandleA(NULL), *p, *ende = NULL, *ort = NULL;
    float *blenden = NULL, *dieses;
    int zahl = 0, stellen = 0;
    BOOL gleich = TRUE;

    if ((logo_fertig && texte_fertig) || !INTRO_WEG || !ist_legobatman()) return;
    while (exe_stueck(&p, &ende))
        for (; p + sizeof(szene) <= ende; p++) {
            if (*p == 'c' && !memcmp(p, szene, sizeof(szene))) { ort = p; zahl++; }
            if (*p != 0xD9 || !(dieses = batman_blenden(p))) continue;
            if (!blenden) blenden = dieses;
            if (dieses != blenden) gleich = FALSE;
            stellen++;
        }
    if (zahl == 1) logo_fertig = exe_schreiben(ort + sizeof(szene) - 6, "_", 1);
    if (texte_fertig || stellen < 5 || !gleich) return;
    ende = exe + ((IMAGE_NT_HEADERS *)(exe + ((IMAGE_DOS_HEADER *)exe)->e_lfanew))->OptionalHeader.SizeOfImage;
    if ((BYTE *)blenden < exe || (BYTE *)blenden + sizeof(float) > ende || IsBadReadPtr(blenden, sizeof(float))) return;
    if (!memcmp(blenden, &vorher, sizeof(float))) texte_fertig = exe_schreiben((BYTE *)blenden, &nachher, sizeof(float));
}
