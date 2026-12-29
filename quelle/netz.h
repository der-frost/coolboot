typedef struct { short art; WORD anschluss; DWORD adresse; char leer[8]; } NetzOrt;
typedef int (WINAPI *NetzBinden_t)(UINT_PTR, const NetzOrt *, int);
typedef int (WINAPI *NetzName_t)(UINT_PTR, NetzOrt *, int *);

static int WINAPI neu_bind(UINT_PTR s, const NetzOrt *ort, int laenge);
static int WINAPI neu_getsockname(UINT_PTR s, NetzOrt *ort, int *laenge);

static Ersatz netz_ersatz[] = {
    { "wsock32.dll", "bind", neu_bind },
    { "wsock32.dll", "getsockname", neu_getsockname },
};
#define NETZ_BINDEN ((NetzBinden_t)netz_ersatz[0].alt)
#define NETZ_NAME ((NetzName_t)netz_ersatz[1].alt)

static UINT_PTR netz_alle[64];
static int netz_anzahl;

static int netz_platz(UINT_PTR s)
{
    int i;
    for (i = 0; i < netz_anzahl && netz_alle[i] != s; i++);
    return i;
}

static int WINAPI neu_bind(UINT_PTR s, const NetzOrt *ort, int laenge)
{
    int fehler = NETZ_BINDEN(s, ort, laenge), i = netz_platz(s);

    if (fehler) return fehler;
    if (i < netz_anzahl) netz_alle[i] = netz_alle[--netz_anzahl];
    if (ort->art == 2 && !ort->adresse && netz_anzahl < ANZAHL(netz_alle)) netz_alle[netz_anzahl++] = s;
    return 0;
}

static int WINAPI neu_getsockname(UINT_PTR s, NetzOrt *ort, int *laenge)
{
    int fehler = NETZ_NAME(s, ort, laenge);
    if (!fehler && netz_platz(s) < netz_anzahl) ort->adresse = 0;
    return fehler;
}

static void netz_umbiegen(void)
{
    if (!GetModuleHandleA("wsock32.dll") || !spiel_ist_in(spiele_mit_netz, ANZAHL(spiele_mit_netz))) return;
    originale_suchen(netz_ersatz, ANZAHL(netz_ersatz));
    if (netz_ersatz[0].alt && netz_ersatz[1].alt) exe_zeiger_tauschen(netz_ersatz, ANZAHL(netz_ersatz));
}
