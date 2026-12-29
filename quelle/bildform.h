static const char bildform_muster[] = "\x80\xBE****\x00\xB8\x03\x00\x00\x00\x75\x04\x8B\x44\x24\x08\xB9****\xA3****\xE8";
#define BILDFORM_STELLE 24

static int *bildform_suchen(void)
{
    BYTE *p, *ende = NULL, *stelle = NULL;
    MEMORY_BASIC_INFORMATION m;
    int i, n = 0, *form;

    while (exe_stueck(&p, &ende))
        for (; p + sizeof(bildform_muster) - 1 <= ende; p++) {
            if (*p != (BYTE)bildform_muster[0]) continue;
            for (i = 1; i < sizeof(bildform_muster) - 1; i++) if (bildform_muster[i] != '*' && p[i] != (BYTE)bildform_muster[i]) break;
            if (i < sizeof(bildform_muster) - 1) continue;
            stelle = p;
            n++;
        }
    if (n != 1) return NULL;
    form = *(int **)(stelle + BILDFORM_STELLE);
    if (!VirtualQuery(form, &m, sizeof(m)) || m.State != MEM_COMMIT || m.AllocationBase != (void *)GetModuleHandleA(NULL)
        || !(m.Protect & (PAGE_READWRITE | PAGE_WRITECOPY))) return NULL;
    return form;
}

static void bildform_voreinstellen(UINT breite, UINT hoehe)
{
    static const float formen[] = { 4.0f / 3, 16.0f / 9, 16.0f / 10 };
    static BOOL fertig;
    int *form;
    float daneben;

    if (fertig || !hoehe) return;
    fertig = TRUE;
    if (!spiel_ist_in(spiele_mit_fester_bildform, ANZAHL(spiele_mit_fester_bildform))) return;
    form = bildform_suchen();
    if (!form || *form < 0 || *form > 2) return;
    daneben = (float)breite / hoehe - formen[*form];
    if (daneben > -0.02f && daneben < 0.02f) *form = 3;
}
