typedef struct { const char *alt, *neu; int laenge, oft; BOOL fertig; } Aenderung;

static Aenderung aenderungen[] = {
    { "\x3D\x00\x08\x00\x00\x76\x05\xB8\x00\x08\x00\x00\x89\x07", "\x3D\x00\x20\x00\x00\x76\x05\xB8\x00\x20\x00\x00\x89\x07", 14, 1 },
    { "\x81\xF9\x00\x08\x00\x00\x76\x05\xB9\x00\x08\x00\x00", "\x81\xF9\x00\x20\x00\x00\x76\x05\xB9\x00\x20\x00\x00", 13, 1 },
    { "\xA1\x70\x60\xD3\x00", "\xB8\x01\x00\x00\x00", 5, 3 },
};

static void aendern(Aenderung *a)
{
    BYTE *p, *ende = NULL, *stelle[4];
    int i, n = 0;

    while (exe_stueck(&p, &ende))
        for (; p + a->laenge <= ende; p++)
            if (*p == (BYTE)a->alt[0] && !memcmp(p, a->alt, a->laenge)) {
                if (n < ANZAHL(stelle)) stelle[n] = p;
                n++;
            }
    if (n != a->oft) return;
    for (i = 0; i < n; i++) exe_schreiben(stelle[i], a->neu, a->laenge);
    a->fertig = TRUE;
}

static void breitbild_richten(void)
{
    int i;
    if (!spiel_ist_in(spiele_mit_breitbild, ANZAHL(spiele_mit_breitbild))) return;
    for (i = 0; i < ANZAHL(aenderungen); i++) if (!aenderungen[i].fertig) aendern(&aenderungen[i]);
}
