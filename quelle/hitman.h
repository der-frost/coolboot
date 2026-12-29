static int h2_muster(const char *text, BYTE *bytes, BYTE *egal)
{
    int n = 0;
    while (*text) {
        while (*text == ' ') text++;
        if (!*text) break;
        egal[n] = *text == '?';
        bytes[n] = 0;
        for (; *text && *text != ' '; text++) if (!egal[n]) bytes[n] = bytes[n] * 16 + (*text <= '9' ? *text - '0' : *text - 'A' + 10);
        n++;
    }
    return n;
}

static BOOL h2_passt(const BYTE *ort, const char *text)
{
    BYTE bytes[64], egal[64];
    int i, n = h2_muster(text, bytes, egal);
    if (IsBadReadPtr(ort, n)) return FALSE;
    for (i = 0; i < n; i++) if (!egal[i] && ort[i] != bytes[i]) return FALSE;
    return TRUE;
}

static BYTE *h2_suchen(const char *text)
{
    BYTE bytes[64], egal[64], *p, *ende = NULL, *gefunden = NULL;
    int i, n = h2_muster(text, bytes, egal);

    while (exe_stueck(&p, &ende))
        for (; p + n <= ende; p++) {
            if (*p != bytes[0]) continue;
            for (i = 1; i < n && (egal[i] || p[i] == bytes[i]); i++);
            if (i < n) continue;
            if (gefunden) return NULL;
            gefunden = p;
        }
    return gefunden;
}

static BYTE *h2_zahl_suchen(DWORD zahl)
{
    BYTE *p, *ende = NULL, *gefunden = NULL;
    while (exe_stueck(&p, &ende))
        for (p = (BYTE *)(((DWORD)p + 3) & ~3u); p + 4 <= ende; p += 4)
            if (*(DWORD *)p == zahl) {
                if (gefunden) return NULL;
                gefunden = p;
            }
    return gefunden;
}

static RECT h2_bild(void)
{
    RECT bild = z.sicht;
    OffsetRect(&bild, z.schirm.left, z.schirm.top);
    return bild;
}

static BOOL h2_maus_draussen(void)
{
    RECT bild = h2_bild();
    POINT p;
    return z.aktiv && !maus_haelt && GetCursorPos(&p) && !PtInRect(&bild, p);
}
