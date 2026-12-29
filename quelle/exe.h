static BOOL exe_stueck(BYTE **anfang, BYTE **ende)
{
    BYTE *exe = (BYTE *)GetModuleHandleA(NULL);
    BYTE *schluss = exe + ((IMAGE_NT_HEADERS *)(exe + ((IMAGE_DOS_HEADER *)exe)->e_lfanew))->OptionalHeader.SizeOfImage;
    BYTE *ort = *ende ? *ende : exe;
    MEMORY_BASIC_INFORMATION m;

    for (; ort < schluss && VirtualQuery(ort, &m, sizeof(m)); ort = (BYTE *)m.BaseAddress + m.RegionSize) {
        if (m.State != MEM_COMMIT || (m.Protect & (PAGE_NOACCESS | PAGE_GUARD))) continue;
        *anfang = ort;
        *ende = (BYTE *)m.BaseAddress + m.RegionSize;
        if (*ende > schluss) *ende = schluss;
        return TRUE;
    }
    return FALSE;
}

static BOOL exe_schreiben(BYTE *ort, const void *neu, int laenge)
{
    DWORD schutz;
    if (!VirtualProtect(ort, laenge, PAGE_EXECUTE_READWRITE, &schutz)) return FALSE;
    memcpy(ort, neu, laenge);
    VirtualProtect(ort, laenge, schutz, &schutz);
    FlushInstructionCache(GetCurrentProcess(), ort, laenge);
    return TRUE;
}

static void exe_zeiger_tauschen(const Ersatz *ersatz, int anzahl)
{
    BYTE *p, *ende = NULL;
    int i;

    while (exe_stueck(&p, &ende))
        for (p = (BYTE *)(((DWORD)p + 3) & ~3u); p + sizeof(void *) <= ende; p += sizeof(void *))
            for (i = 0; i < anzahl; i++)
                if (*(void **)p == ersatz[i].alt) zeiger_tauschen((void **)p, ersatz[i].neu);
}
