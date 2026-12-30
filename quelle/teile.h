#if defined(SPIEL_CONTRACTS) || defined(SPIEL_HITMAN2) || defined(SPIEL_SYBERIA2) || defined(SPIEL_MAFIA)
#define MIT_DIRECT3D8
#endif
#if defined(SPIEL_SYBERIA) || defined(SPIEL_SYBERIA2)
#define MIT_SYBERIA
#endif
#if defined(SPIEL_HITMAN2) || defined(SPIEL_BLOODMONEY)
#define MIT_GLACIER
#endif
#if defined(SPIEL_CONTRACTS) || defined(MIT_GLACIER)
#define MIT_HITMAN
#endif
#if defined(MIT_HITMAN) || defined(SPIEL_CODENAME)
#define MIT_ANZEIGEN
#endif
#if defined(MIT_HITMAN) || defined(SPIEL_RISEN1) || defined(SPIEL_RISEN3) || defined(SPIEL_METRO) || defined(SPIEL_ABSOLUTION) || defined(SPIEL_CODENAME) || defined(SPIEL_FEAR) || defined(SPIEL_FEAR2) || defined(SPIEL_MAFIA)
#define MIT_FESTHALTEN
#endif
#if defined(MIT_ANZEIGEN) || defined(SPIEL_DARKSECTOR) || defined(SPIEL_LEGO) || defined(SPIEL_LEGOBATMAN) || defined(SPIEL_ABSOLUTION) || defined(SPIEL_MAFIA)
#define MIT_EXE
#endif
#if defined(SPIEL_METRO) || defined(SPIEL_ABSOLUTION)
#define MIT_LEISTE
#endif
#if defined(SPIEL_MAFIA) || defined(SPIEL_DARKSECTOR) || defined(SPIEL_SPACEMARINE) || defined(SPIEL_CONTRACTS)
#define MIT_FILTER
#endif

#ifndef SPIEL_DARKSECTOR
#define netz_umbiegen()
#define breitbild_richten()
#endif

#if !defined(SPIEL_LEGO) && !defined(SPIEL_LEGOBATMAN)
#define spiel_ohne_maus() FALSE
#define suche_umbiegen()
#endif
#ifndef SPIEL_LEGO
#define bildform_voreinstellen(b, h)
#endif

#ifndef SPIEL_LEGOBATMAN
#define batman_logo_weg()
#endif

#ifndef SPIEL_RISEN1
#define spiel_zu_leise() FALSE
#define ton_nachsehen()
#define maus_meldung(meldung) FALSE
#define maus_halten_eins()
#endif
#if !defined(SPIEL_RISEN1) || defined(_WIN64)
#define speicher_richten()
#endif

#ifndef SPIEL_RISEN2
#define spiel_mit_grober_uhr() FALSE
#define maus_halten_zwei()
#ifndef SPIEL_RISEN3
#define maus_richten()
#endif
#endif

#ifndef SPIEL_RISEN3
#define schlaf_genau()
#define maus_halten_drei()
#endif

#ifndef MIT_LEISTE
#define spiel_schaltet_selbst() FALSE
#define leiste_nachsehen()
#endif

#ifndef SPIEL_METRO
#define metro_bild_richten()
#define metro_tasten_freigeben()
#define maus_halten_metro()
#define dxgi_umbiegen()
#endif

#ifndef SPIEL_ABSOLUTION
#define maus_halten_absolution()
#define abs_beim_laden()
#endif

#if defined(SPIEL_FALLOUT) || defined(SPIEL_FALLOUT2)
#define MIT_FALLOUT
#endif
#ifndef MIT_FALLOUT
#define aufloesungspatch() FALSE
#define patch_maus_umbiegen()
#ifndef MIT_SYBERIA
#define alte_eingabe_umbiegen()
#endif
#endif

#ifdef MIT_SYBERIA
#define SPIELFENSTER(h) ((h) == z.fenster || ((h) && (h) == sy_bildfenster))
#else
#define SPIELFENSTER(h) ((h) == z.fenster)
#define syberia_einbauen(d3d)
#define syberia_nachsehen()
#endif

#ifndef MIT_HITMAN
#define CONTROLLER FALSE
#ifdef SPIEL_ABSOLUTION
#define contracts_form(b, h) abs_form(b, h)
#define contracts_maus_lesen(p) abs_maus_lesen(p)
#define contracts_maus_setzen(x, y) abs_maus_setzen(x, y)
#define anzeigen_fenster(b, h) abs_fenstergroesse(b, h)
#else
#ifdef MIT_SYBERIA
#define contracts_maus_lesen(p) syberia_maus_lesen(p)
#else
#define contracts_maus_lesen(p) FALSE
#endif
#ifdef SPIEL_CODENAME
#define contracts_maus_setzen(x, y) codename_maus_setzen()
#elif defined(SPIEL_FEAR)
#define contracts_maus_setzen(x, y) fear_gesetzt()
#elif defined(SPIEL_FEAR2)
#define contracts_maus_setzen(x, y) fear2_gesetzt()
#else
#define contracts_maus_setzen(x, y) FALSE
#endif
#endif
#define contracts_maus_einbauen()
#ifdef SPIEL_CODENAME
#define contracts_zeiger() codename_zeiger()
#elif defined(MIT_SYBERIA)
#define contracts_zeiger() syberia_zeiger()
#else
#define contracts_zeiger() FALSE
#endif
#define contracts_pad_einbauen()
#define maus_halten_contracts()
#define pad_meldung(meldung, l)
#endif

#ifndef MIT_ANZEIGEN
#ifndef SPIEL_ABSOLUTION
#define contracts_form(b, h)
#define anzeigen_fenster(b, h)
#endif
#define contracts_geraet(dev)
#define contracts_bild_richten()
#define contracts_einbauen()
#define anzeigen_anlegen(b, h)
#define anzeigen_puffer(b, h)
#define anzeigen_geraet(dev)
#define anzeigen_bild()
#define anzeigen_vorbereiten()
#define anzeigen_einbauen()
#define anzeigen_aufraeumen()
#define einblendung(an)
#endif

#ifndef MIT_DIRECT3D8
#define d3dx_umbiegen()
#endif

#ifdef MIT_ANZEIGEN
#define EIGENES_D3DX gr.kb
#else
#define EIGENES_D3DX TRUE
#define kleine_kopie(flaeche) NULL
#define loslassen(flaeche)
#endif

#if !defined(MIT_GLACIER) && !defined(SPIEL_CODENAME) && !defined(MIT_SYBERIA) && !defined(SPIEL_FEAR) && !defined(SPIEL_LEGOBATMAN)
#define spiel_hoechstens_60() FALSE
#endif

#ifndef SPIEL_CODENAME
#define codename_einbauen(d3d)
#define maus_halten_codename()
#endif

#ifndef SPIEL_FEAR
#define maus_halten_fear()
#define fear_umbiegen()
#endif

#ifndef SPIEL_FEAR2
#define maus_halten_fear2()
#define fear2_umbiegen()
#endif

#ifndef SPIEL_MAFIA
#define maus_halten_mafia()
#define mafia_einbauen()
#define mafia_beim_laden()
#endif

#ifndef SPIEL_CONTRACTS
#define ist_contracts() FALSE
#endif

#ifndef SPIEL_HITMAN2
#define ist_hitman2() FALSE
#define hitman2_einbauen()
#define hitman2_mithoeren()
#define hitman2_figur_bild()
#define hitman2_pad_bild()
#define maus_halten_hitman2()
#define H2_UHR_DA FALSE
#endif

#ifndef SPIEL_BLOODMONEY
#define ist_blood_money() FALSE
#define blood_bild()
#define maus_halten_blood()
#define schrift_vorher(dev) 0
#define schrift_nachher(dev, stufen)
#define bp_mausstand(daten, knoepfe)
#endif

#if !defined(SPIEL_RISEN1) && !defined(SPIEL_RISEN2) && !defined(SPIEL_RISEN3) && !defined(SPIEL_BLOODMONEY) && !defined(SPIEL_ABSOLUTION) \
    && !defined(SPIEL_CODENAME) && !defined(MIT_SYBERIA)
#define spiel_ohne_fenstermeldungen() FALSE
#endif
