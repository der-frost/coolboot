static BOOL maus_haelt;

static void im_bild_halten(BOOL spielt)
{
    static DWORD gehalten_um;
    static RECT gehalten;
    DWORD jetzt = GetTickCount();
    POINT p;
    RECT r;

    if (!spielt || !z.aktiv || park.fenster || !im_vordergrund()) {
        if (maus_haelt && GetClipCursor(&r) && EqualRect(&r, &gehalten)) ClipCursor(NULL);
        maus_haelt = FALSE;
        return;
    }
    if (maus_haelt && jetzt - gehalten_um < 100) return;
    r = z.sicht;
    OffsetRect(&r, z.schirm.left, z.schirm.top);
    if (!maus_haelt && GetAsyncKeyState(VK_LBUTTON) < 0 && GetCursorPos(&p) && !PtInRect(&r, p)) return;
    if (ClipCursor(&r) && GetClipCursor(&gehalten)) maus_haelt = TRUE;
    gehalten_um = jetzt;
}
