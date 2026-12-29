#ifndef D3D9_KLEIN_H
#define D3D9_KLEIN_H

#include <windows.h>

typedef struct {
    UINT BackBufferWidth, BackBufferHeight;
    DWORD BackBufferFormat;
    UINT BackBufferCount;
    DWORD MultiSampleType, MultiSampleQuality;
    DWORD SwapEffect;
    HWND hDeviceWindow;
    BOOL Windowed;
    BOOL EnableAutoDepthStencil;
    DWORD AutoDepthStencilFormat;
    DWORD Flags;
    UINT FullScreen_RefreshRateInHz;
    UINT PresentationInterval;
} D3DPRESENT_PARAMETERS;

typedef struct { UINT Width, Height, RefreshRate; DWORD Format; } D3DDISPLAYMODE;
typedef struct { UINT AdapterOrdinal; DWORD DeviceType; HWND hFocusWindow; DWORD BehaviorFlags; } D3DDEVICE_CREATION_PARAMETERS;

#define D3D_SDK_VERSION 32
#define D3DDEVTYPE_HAL 1
#define D3DDEVTYPE_NULLREF 4
#define D3DFMT_A8R8G8B8 21
#define D3DFMT_X8R8G8B8 22
#define D3DFMT_A2R10G10B10 35
#define D3DSWAPEFFECT_DISCARD 1
#define D3DSWAPEFFECT_COPY 3
#define D3DPRESENT_INTERVAL_ONE 1
#define D3DPRESENT_INTERVAL_IMMEDIATE 0x80000000u
#define D3DERR_INVALIDCALL ((HRESULT)0x8876086C)
#define D3DERR_NOTAVAILABLE ((HRESULT)0x8876086A)

enum { D3D_GetAdapterModeCount = 6, D3D_EnumAdapterModes = 7, D3D_GetAdapterDisplayMode = 8, D3D_GetAdapterMonitor = 15, D3D_CreateDevice = 16, D3D_CreateDeviceEx = 20 };

enum {
    DEV_AddRef = 1, DEV_Release = 2, DEV_GetDisplayMode = 8, DEV_GetCreationParameters = 9, DEV_SetCursorPosition = 11, DEV_GetSwapChain = 14,
    DEV_Reset = 16, DEV_Present = 17, DEV_CreateTexture = 23, DEV_CreateRenderTarget = 28, DEV_CreateDepthStencilSurface = 29,
    DEV_UpdateSurface = 30, DEV_StretchRect = 34, DEV_GetRenderTarget = 38, DEV_GetDepthStencilSurface = 40, DEV_Clear = 43, DEV_SetTransform = 44,
    DEV_SetViewport = 47, DEV_GetViewport = 48, DEV_SetRenderState = 57, DEV_GetRenderState = 58,
    DEV_BeginStateBlock = 60, DEV_EndStateBlock = 61, DEV_GetTexture = 64, DEV_SetTexture = 65, DEV_GetTextureStageState = 66, DEV_SetTextureStageState = 67,
    DEV_SetScissorRect = 75,
    DEV_DrawPrimitive = 81, DEV_DrawIndexedPrimitive = 82, DEV_DrawPrimitiveUP = 83, DEV_DrawIndexedPrimitiveUP = 84,
    DEV_CreateVertexDeclaration = 86, DEV_SetVertexDeclaration = 87, DEV_SetFVF = 89, DEV_GetFVF = 90, DEV_CreateVertexShader = 91, DEV_SetVertexShader = 92,
    DEV_GetVertexShader = 93, DEV_SetVertexShaderConstantF = 94, DEV_GetVertexShaderConstantF = 95, DEV_GetPixelShader = 108, DEV_PresentEx = 121, DEV_ResetEx = 132
};

#define METHODE(objekt, stelle) ((*(void ***)(objekt))[stelle])

#endif
