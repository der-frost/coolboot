typedef LONG (WINAPI *CnUmstellen_t)(LPCWSTR, DEVMODEW *, HWND, DWORD, void *);
static CnUmstellen_t cn_echt_umstellen;

static LONG WINAPI cn_nicht_umstellen(LPCWSTR schirm, DEVMODEW *m, HWND fenster, DWORD f, void *p)
{
    return f & CDS_TEST ? cn_echt_umstellen(schirm, m, fenster, f, p) : DISP_CHANGE_SUCCESSFUL;
}

static void cn_schirm_schuetzen(void)
{
    BYTE *dll = (BYTE *)GetModuleHandleA("dxwrapper.dll");
    CnUmstellen_t *platz;

    if (!dll || cn_echt_umstellen || cn_dateigroesse(dll) < 0x7C27D4) return;
    platz = (CnUmstellen_t *)(dll + 0x7C27D0);
    if (memcmp(dll + 0xA7120, "\x55\x8B\xEC\x6A\xFF\x68", 6) || dll[0xA7178] != 0xA1 || *(void **)(dll + 0xA7179) != platz || !*platz) return;
    cn_echt_umstellen = *platz;
    zeiger_tauschen((void **)platz, cn_nicht_umstellen);
}
