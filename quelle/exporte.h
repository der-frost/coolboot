static void *export_suchen(HMODULE dll, const char *name)
{
    BYTE *b = (BYTE *)dll;
    IMAGE_NT_HEADERS *kopf = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    IMAGE_DATA_DIRECTORY *ort = &kopf->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    IMAGE_EXPORT_DIRECTORY *liste = (IMAGE_EXPORT_DIRECTORY *)(b + ort->VirtualAddress);
    DWORD *namen = (DWORD *)(b + (DWORD)liste->AddressOfNames);
    WORD *nummern = (WORD *)(b + (DWORD)liste->AddressOfNameOrdinals);
    DWORD *adressen = (DWORD *)(b + (DWORD)liste->AddressOfFunctions);
    DWORD i, stelle;

    for (i = 0; i < liste->NumberOfNames; i++)
        if (!strcmp((char *)(b + namen[i]), name)) {
            stelle = adressen[nummern[i]];
            if (stelle >= ort->VirtualAddress && stelle < ort->VirtualAddress + ort->Size) break;
            return b + stelle;
        }
    return (void *)GetProcAddress(dll, name);
}

static void *echte_adresse(const char *dll, const char *name)
{
    typedef FARPROC (WINAPI *Holen)(HMODULE, LPCSTR);
    static Holen holen;
    if (!holen) holen = (Holen)export_suchen(GetModuleHandleA("kernel32.dll"), "GetProcAddress");
    return (void *)holen(GetModuleHandleA(dll), name);
}
