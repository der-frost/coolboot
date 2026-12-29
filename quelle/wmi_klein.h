#ifndef WMI_KLEIN_H
#define WMI_KLEIN_H

#include <windows.h>

typedef struct { WORD art, leer[3]; WCHAR *text; void *rest; } ComWert;
#define COM_TEXT 8

typedef HRESULT (WINAPI *CoAnlegen_t)(const GUID *, void *, DWORD, const GUID *, void **);
typedef HRESULT (WINAPI *CoRechte_t)(void *, DWORD, DWORD, WCHAR *, DWORD, DWORD, void *, DWORD);
typedef WCHAR *(WINAPI *ComText_t)(const WCHAR *);
typedef void (WINAPI *ComTextWeg_t)(WCHAR *);
typedef HRESULT (WINAPI *ComWertWeg_t)(ComWert *);
typedef ULONG (WINAPI *ComWeg_t)(void *);
typedef HRESULT (WINAPI *WmiVerbinden_t)(void *, WCHAR *, WCHAR *, WCHAR *, WCHAR *, LONG, WCHAR *, void *, void **);
typedef HRESULT (WINAPI *WmiAlle_t)(void *, WCHAR *, LONG, void *, void **);
typedef HRESULT (WINAPI *WmiFrage_t)(void *, WCHAR *, WCHAR *, LONG, void *, void **);
typedef HRESULT (WINAPI *WmiWeiter_t)(void *, LONG, ULONG, void **, ULONG *);
typedef HRESULT (WINAPI *WmiWert_t)(void *, const WCHAR *, LONG, ComWert *, LONG *, LONG *);

#define COM_Release 2
#define WMI_ConnectServer 3
#define WMI_CreateInstanceEnum 18
#define WMI_ExecQuery 20
#define WMI_Next 4
#define WMI_Get 4

static const GUID wmi_klasse = { 0x4590F811, 0x1D3A, 0x11D0, { 0x89, 0x1F, 0x00, 0xAA, 0x00, 0x4B, 0x2E, 0x24 } };
static const GUID wmi_tuer = { 0xDC12A687, 0x737F, 0x11CF, { 0x88, 0x4D, 0x00, 0xAA, 0x00, 0x4B, 0x2E, 0x24 } };

#endif
