static BOOL nach_maus_gefragt(LPCSTR name)
{
    return name && !lstrcmpiA(name, "ALT_MOUSE_INPUT");
}

static UINT WINAPI patch_GetPrivateProfileIntA(LPCSTR teil, LPCSTR name, INT sonst, LPCSTR datei)
{
    return nach_maus_gefragt(name) ? 1 : GetPrivateProfileIntA(teil, name, sonst, datei);
}

static DWORD WINAPI patch_GetPrivateProfileStringA(LPCSTR teil, LPCSTR name, LPCSTR sonst, LPSTR ziel, DWORD platz, LPCSTR datei)
{
    if (!nach_maus_gefragt(name) || !ziel || platz < 2) return GetPrivateProfileStringA(teil, name, sonst, ziel, platz, datei);
    lstrcpyA(ziel, "1");
    return 1;
}

static UINT WINAPI patch_GetPrivateProfileIntW(LPCWSTR teil, LPCWSTR name, INT sonst, LPCWSTR datei)
{
    return name && !lstrcmpiW(name, L"ALT_MOUSE_INPUT") ? 1 : GetPrivateProfileIntW(teil, name, sonst, datei);
}

static DWORD WINAPI patch_GetPrivateProfileStringW(LPCWSTR teil, LPCWSTR name, LPCWSTR sonst, LPWSTR ziel, DWORD platz, LPCWSTR datei)
{
    if (!name || lstrcmpiW(name, L"ALT_MOUSE_INPUT") || !ziel || platz < 2) return GetPrivateProfileStringW(teil, name, sonst, ziel, platz, datei);
    lstrcpyW(ziel, L"1");
    return 1;
}

static Ersatz patch_ersatz[] = {
    { "kernel32.dll", "GetPrivateProfileIntA", patch_GetPrivateProfileIntA },
    { "kernel32.dll", "GetPrivateProfileStringA", patch_GetPrivateProfileStringA },
    { "kernel32.dll", "GetPrivateProfileIntW", patch_GetPrivateProfileIntW },
    { "kernel32.dll", "GetPrivateProfileStringW", patch_GetPrivateProfileStringW },
};

static void patch_maus_umbiegen(void)
{
    if (!aufloesungspatch()) return;
    originale_suchen(patch_ersatz, ANZAHL(patch_ersatz));
    importe_tauschen(GetModuleHandleA("f1_res.dll"), patch_ersatz, ANZAHL(patch_ersatz));
}
