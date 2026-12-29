#ifndef DXGI_KLEIN_H
#define DXGI_KLEIN_H

#include <windows.h>

typedef struct {
    UINT Width, Height, HzOben, HzUnten;
    DWORD Format, Zeilen, Skalierung;
} DXGI_MODE_DESC;

typedef struct {
    DXGI_MODE_DESC BufferDesc;
    UINT SampleCount, SampleQuality;
    DWORD BufferUsage;
    UINT BufferCount;
    HWND OutputWindow;
    BOOL Windowed;
    DWORD SwapEffect;
    UINT Flags;
} DXGI_SWAP_CHAIN_DESC;

#define DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH 2
#define DXGI_PRESENT_TEST 1
#define DXGI_STATUS_OCCLUDED ((HRESULT)0x087A0001)

enum { FAB_EnumAdapters = 7, FAB_MakeWindowAssociation = 8, FAB_CreateSwapChain = 10 };
enum {
    KETTE_Present = 8, KETTE_GetBuffer = 9, KETTE_SetFullscreenState = 10, KETTE_GetFullscreenState = 11, KETTE_GetDesc = 12,
    KETTE_ResizeBuffers = 13, KETTE_ResizeTarget = 14, KETTE_GetContainingOutput = 15
};

static const GUID dxgi_fabrik = { 0x7B7166EC, 0x21C7, 0x44AE, { 0xB2, 0x1A, 0xC9, 0xAE, 0x32, 0x1A, 0xE3, 0x69 } };

#endif
