static LONG WINAPI speicher_ausnahme(EXCEPTION_POINTERS *e)
{
    EXCEPTION_RECORD *r = e->ExceptionRecord;
    CONTEXT *c = e->ContextRecord;
    const BYTE *b = (const BYTE *)c->Eip;
    DWORD *ziel;
    int nummer;

    if (r->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || r->NumberParameters < 2 || r->ExceptionInformation[0] ) return 0;
    if (b[0] != 0x66 || b[1] != 0x8B || (b[2] & 0xC0) != 0x40 || b[3] != 0x1C) return 0;
    nummer = b[2] >> 3 & 7;
    ziel = nummer == 0 ? &c->Eax : nummer == 1 ? &c->Ecx : &c->Edx;
    b += 4;
    if (nummer == 0) {
        if (memcmp(b, "\x25\xF8\xFF\0\0\x3D\xD0\xCA\0", 10)) return 0;
        b += 10;
    }
    else {
        if (nummer > 2 || b[0] != 0x81 || b[1] != (0xE0 | nummer) || memcmp(b + 2, "\xF8\xFF\0\0\x81", 5)
            || b[7] != (0xF8 | nummer) || memcmp(b + 8, "\xD0\xCA\0", 4)) return 0;
        b += 12;
    }
    if (b[0] != 0x74 || memcmp(b + 2, "\xBA\x0E\0\0", 5)) return 0;
    *ziel &= 0xFFFF0000;
    c->Eip += 4;
    return -1;
}

static void speicher_richten(void)
{
    typedef void *(WINAPI *Anmelden_t)(ULONG, void *);
    static BOOL fertig;
    Anmelden_t anmelden;

    if (fertig || !spiel_ist_in(spiele_mit_smartheap, ANZAHL(spiele_mit_smartheap))) return;
    anmelden = (Anmelden_t)GetProcAddress(GetModuleHandleA("kernel32.dll"), "AddVectoredExceptionHandler");
    fertig = anmelden && anmelden(1, speicher_ausnahme);
}
