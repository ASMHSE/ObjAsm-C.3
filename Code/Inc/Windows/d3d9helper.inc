;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\d3d9helper.h
;             Created on (UTC) 27/11/2026 12:29:15
;             Last modified on (UTC) 21/06/2021 16:00:22

ifndef _D3D9_H_
  ifndef _D3D9_H_
  _D3D9_H_ equ <>
  endif
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    ifndef DIRECT3D_VERSION
      ifndef DIRECT3D_VERSION
      DIRECT3D_VERSION equ 0900h
      endif
    endif
    if (DIRECT3D_VERSION ge 0900h)
      ifndef D3D_SDK_VERSION
      D3D_SDK_VERSION equ (31 or 80000000h)
      endif
      include stdlib.inc ;stdlib.h (Header Mapping)
      ifndef COM_NO_WINDOWS_H
      COM_NO_WINDOWS_H equ <>
      endif
      include objbase.inc
      include windows.inc
      if  not Defined(HMONITOR_DECLARED) and (WINVER lt 0500h)
        ifndef HMONITOR_DECLARED
        HMONITOR_DECLARED equ <>
        endif
        DECLARE_HANDLE HMONITOR
      endif
      ifndef D3DAPI
      D3DAPI equ <WINAPI>
      endif
      DEFINE_GUID IID_IDirect3D9, 81bdcbcah, 64d4h, 426dh, 0aeh, 8dh, 0adh, 1h, 47h, 0f4h, 27h, 5ch
      DEFINE_GUID IID_IDirect3DDevice9, 0d0223b96h, 0bf7ah, 43fdh, 92h, 0bdh, 0a4h, 3bh, 0dh, 82h, 0b9h, 0ebh
      DEFINE_GUID IID_IDirect3DResource9, 5eec05dh, 8f7dh, 4362h, 0b9h, 99h, 0d1h, 0bah, 0f3h, 57h, 0c7h, 4h
      DEFINE_GUID IID_IDirect3DBaseTexture9, 580ca87eh, 1d3ch, 4d54h, 99h, 1dh, 0b7h, 0d3h, 0e3h, 0c2h, 98h, 0ceh
      DEFINE_GUID IID_IDirect3DTexture9, 85c31227h, 3de5h, 4f00h, 9bh, 3ah, 0f1h, 1ah, 0c3h, 8ch, 18h, 0b5h
      DEFINE_GUID IID_IDirect3DCubeTexture9, 0fff32f81h, 0d953h, 473ah, 92h, 23h, 93h, 0d6h, 52h, 0abh, 0a9h, 3fh
      DEFINE_GUID IID_IDirect3DVolumeTexture9, 2518526ch, 0e789h, 4111h, 0a7h, 0b9h, 47h, 0efh, 32h, 8dh, 13h, 0e6h
      DEFINE_GUID IID_IDirect3DVertexBuffer9, 0b64bb1b5h, 0fd70h, 4df6h, 0bfh, 91h, 19h, 0d0h, 0a1h, 24h, 55h, 0e3h
      DEFINE_GUID IID_IDirect3DIndexBuffer9, 7c9dd65eh, 0d3f7h, 4529h, 0ach, 0eeh, 78h, 58h, 30h, 0ach, 0deh, 35h
      DEFINE_GUID IID_IDirect3DSurface9, 0cfbaf3ah, 9ff6h, 429ah, 99h, 0b3h, 0a2h, 79h, 6ah, 0f8h, 0b8h, 9bh
      DEFINE_GUID IID_IDirect3DVolume9, 24f416e6h, 1f67h, 4aa7h, 0b8h, 8eh, 0d3h, 3fh, 6fh, 31h, 28h, 0a1h
      DEFINE_GUID IID_IDirect3DSwapChain9, 794950f2h, 0adfch, 458ah, 90h, 5eh, 10h, 0a1h, 0bh, 0bh, 50h, 3bh
      DEFINE_GUID IID_IDirect3DVertexDeclaration9, 0dd13c59ch, 36fah, 4098h, 0a8h, 0fbh, 0c7h, 0edh, 39h, 0dch, 85h, 46h
      DEFINE_GUID IID_IDirect3DVertexShader9, 0efc5557eh, 6265h, 4613h, 8ah, 94h, 43h, 85h, 78h, 89h, 0ebh, 36h
      DEFINE_GUID IID_IDirect3DPixelShader9, 6d3bdbdch, 5b02h, 4415h, 0b8h, 52h, 0ceh, 5eh, 8bh, 0cch, 0b2h, 89h
      DEFINE_GUID IID_IDirect3DStateBlock9, 0b07c4fe5h, 310dh, 4ba8h, 0a2h, 3ch, 4fh, 0fh, 20h, 6fh, 21h, 8bh
      DEFINE_GUID IID_IDirect3DQuery9, 0d9771460h, 0a695h, 4f26h, 0bbh, 0d3h, 27h, 0b8h, 40h, 0b5h, 41h, 0cch
      ;[...]
      include d3d9types.inc
      include d3d9caps.inc
      Direct3DCreate9 proto WIN_STD_CALL_CONV :UINT
      ifndef INTERFACE
      INTERFACE equ <IDirect3D9>
      endif
      COM_INTERFACE_BEG IDirect3D9, IUnknown, <81BDCBCA-64D4-426D-AE8D-AD0147F4275C>
        COM_MTD_STD RegisterSoftwareDevice, ptr
        COM_MTD_STD GetAdapterCount
        COM_MTD_STD GetAdapterIdentifier, UINT, DWORD, ptr D3DADAPTER_IDENTIFIER9
        COM_MTD_STD GetAdapterModeCount, UINT, D3DFORMAT
        COM_MTD_STD EnumAdapterModes, UINT, D3DFORMAT, UINT, ptr D3DDISPLAYMODE
        COM_MTD_STD GetAdapterDisplayMode, UINT, ptr D3DDISPLAYMODE
        COM_MTD_STD CheckDeviceType, UINT, D3DDEVTYPE, D3DFORMAT, D3DFORMAT, BOOL
        COM_MTD_STD CheckDeviceFormat, UINT, D3DDEVTYPE, D3DFORMAT, DWORD, D3DRESOURCETYPE, D3DFORMAT
        COM_MTD_STD CheckDeviceMultiSampleType, UINT, D3DDEVTYPE, D3DFORMAT, BOOL, D3DMULTISAMPLE_TYPE, ptr DWORD
        COM_MTD_STD CheckDepthStencilMatch, UINT, D3DDEVTYPE, D3DFORMAT, D3DFORMAT, D3DFORMAT
        COM_MTD_STD CheckDeviceFormatConversion, UINT, D3DDEVTYPE, D3DFORMAT, D3DFORMAT
        COM_MTD_STD GetDeviceCaps, UINT, D3DDEVTYPE, ptr D3DCAPS9
        COM_MTD_STD GetAdapterMonitor, UINT
        COM_MTD_STD CreateDevice, UINT, D3DDEVTYPE, HWND, DWORD, ptr D3DPRESENT_PARAMETERS, ptr ptr IDirect3DDevice9
      COM_INTERFACE_END

      LPDIRECT3D9 typedef ptr IDirect3D9
      PDIRECT3D9 typedef ptr IDirect3D9
      IDirect3D9_QueryInterface macro p, a, b
        .err <IDirect3D9_QueryInterface: C code, not translated>
        exitm <0>
      endm
      IDirect3D9_AddRef macro p
        .err <IDirect3D9_AddRef: C code, not translated>
        exitm <0>
      endm
      IDirect3D9_Release macro p
        .err <IDirect3D9_Release: C code, not translated>
        exitm <0>
      endm
      IDirect3D9_RegisterSoftwareDevice macro p, a
        .err <IDirect3D9_RegisterSoftwareDevice: C code, not translated>
        exitm <0>
      endm
      IDirect3D9_GetAdapterCount macro p
        .err <IDirect3D9_GetAdapterCount: C code, not translated>
        exitm <0>
      endm
      IDirect3D9_GetAdapterIdentifier macro p, a, b, c_
        .err <IDirect3D9_GetAdapterIdentifier: C code, not translated>
        exitm <0>
      endm
      IDirect3D9_GetAdapterModeCount macro p, a, b
        .err <IDirect3D9_GetAdapterModeCount: C code, not translated>
        exitm <0>
      endm
      IDirect3D9_EnumAdapterModes macro p, a, b, c_, d
        .err <IDirect3D9_EnumAdapterModes: C code, not translated>
        exitm <0>
      endm
      IDirect3D9_GetAdapterDisplayMode macro p, a, b
        .err <IDirect3D9_GetAdapterDisplayMode: C code, not translated>
        exitm <0>
      endm
      IDirect3D9_CheckDeviceType macro p, a, b, c_, d, e
        .err <IDirect3D9_CheckDeviceType: C code, not translated>
        exitm <0>
      endm
      IDirect3D9_CheckDeviceFormat macro p, a, b, c_, d, e, f
        .err <IDirect3D9_CheckDeviceFormat: C code, not translated>
        exitm <0>
      endm
      IDirect3D9_CheckDeviceMultiSampleType macro p, a, b, c_, d, e, f
        .err <IDirect3D9_CheckDeviceMultiSampleType: C code, not translated>
        exitm <0>
      endm
      IDirect3D9_CheckDepthStencilMatch macro p, a, b, c_, d, e
        .err <IDirect3D9_CheckDepthStencilMatch: C code, not translated>
        exitm <0>
      endm
      IDirect3D9_CheckDeviceFormatConversion macro p, a, b, c_, d
        .err <IDirect3D9_CheckDeviceFormatConversion: C code, not translated>
        exitm <0>
      endm
      IDirect3D9_GetDeviceCaps macro p, a, b, c_
        .err <IDirect3D9_GetDeviceCaps: C code, not translated>
        exitm <0>
      endm
      IDirect3D9_GetAdapterMonitor macro p, a
        .err <IDirect3D9_GetAdapterMonitor: C code, not translated>
        exitm <0>
      endm
      IDirect3D9_CreateDevice macro p, a, b, c_, d, e, f
        .err <IDirect3D9_CreateDevice: C code, not translated>
        exitm <0>
      endm
      ifndef INTERFACE
      INTERFACE equ <IDirect3DDevice9>
      endif
      COM_INTERFACE_BEG IDirect3DDevice9, IUnknown, <D0223B96-BF7A-43FD-92BD-A43B0D82B9EB>
        COM_MTD_STD TestCooperativeLevel
        COM_MTD_STD GetAvailableTextureMem
        COM_MTD_STD EvictManagedResources
        COM_MTD_STD GetDirect3D, ptr ptr IDirect3D9
        COM_MTD_STD GetDeviceCaps, ptr D3DCAPS9
        COM_MTD_STD GetDisplayMode, UINT, ptr D3DDISPLAYMODE
        COM_MTD_STD GetCreationParameters, ptr D3DDEVICE_CREATION_PARAMETERS
        COM_MTD_STD SetCursorProperties, UINT, UINT, ptr IDirect3DSurface9
        COM_MTD_STD SetCursorPosition, SDWORD, SDWORD, DWORD
        COM_MTD_STD ShowCursor, BOOL
        COM_MTD_STD CreateAdditionalSwapChain, ptr D3DPRESENT_PARAMETERS, ptr ptr IDirect3DSwapChain9
        COM_MTD_STD GetSwapChain, UINT, ptr ptr IDirect3DSwapChain9
        COM_MTD_STD GetNumberOfSwapChains
        COM_MTD_STD Reset, ptr D3DPRESENT_PARAMETERS
        COM_MTD_STD Present, ptr RECT, ptr RECT, HWND, ptr RGNDATA
        COM_MTD_STD GetBackBuffer, UINT, UINT, D3DBACKBUFFER_TYPE, ptr ptr IDirect3DSurface9
        COM_MTD_STD GetRasterStatus, UINT, ptr D3DRASTER_STATUS
        COM_MTD_STD SetDialogBoxMode, BOOL
        COM_MTD_STD SetGammaRamp, UINT, DWORD, ptr D3DGAMMARAMP
        COM_MTD_STD GetGammaRamp, UINT, ptr D3DGAMMARAMP
        COM_MTD_STD CreateTexture, UINT, UINT, UINT, DWORD, D3DFORMAT, D3DPOOL, ptr ptr IDirect3DTexture9, ptr HANDLE
        COM_MTD_STD CreateVolumeTexture, UINT, UINT, UINT, UINT, DWORD, D3DFORMAT, D3DPOOL, ptr ptr IDirect3DVolumeTexture9, ptr HANDLE
        COM_MTD_STD CreateCubeTexture, UINT, UINT, DWORD, D3DFORMAT, D3DPOOL, ptr ptr IDirect3DCubeTexture9, ptr HANDLE
        COM_MTD_STD CreateVertexBuffer, UINT, DWORD, DWORD, D3DPOOL, ptr ptr IDirect3DVertexBuffer9, ptr HANDLE
        COM_MTD_STD CreateIndexBuffer, UINT, DWORD, D3DFORMAT, D3DPOOL, ptr ptr IDirect3DIndexBuffer9, ptr HANDLE
        COM_MTD_STD CreateRenderTarget, UINT, UINT, D3DFORMAT, D3DMULTISAMPLE_TYPE, DWORD, BOOL, ptr ptr IDirect3DSurface9, ptr HANDLE
        COM_MTD_STD CreateDepthStencilSurface, UINT, UINT, D3DFORMAT, D3DMULTISAMPLE_TYPE, DWORD, BOOL, ptr ptr IDirect3DSurface9, ptr HANDLE
        COM_MTD_STD UpdateSurface, ptr IDirect3DSurface9, ptr RECT, ptr IDirect3DSurface9, ptr POINT
        COM_MTD_STD UpdateTexture, ptr IDirect3DBaseTexture9, ptr IDirect3DBaseTexture9
        COM_MTD_STD GetRenderTargetData, ptr IDirect3DSurface9, ptr IDirect3DSurface9
        COM_MTD_STD GetFrontBufferData, UINT, ptr IDirect3DSurface9
        COM_MTD_STD StretchRect, ptr IDirect3DSurface9, ptr RECT, ptr IDirect3DSurface9, ptr RECT, D3DTEXTUREFILTERTYPE
        COM_MTD_STD ColorFill, ptr IDirect3DSurface9, ptr RECT, D3DCOLOR
        COM_MTD_STD CreateOffscreenPlainSurface, UINT, UINT, D3DFORMAT, D3DPOOL, ptr ptr IDirect3DSurface9, ptr HANDLE
        COM_MTD_STD SetRenderTarget, DWORD, ptr IDirect3DSurface9
        COM_MTD_STD GetRenderTarget, DWORD, ptr ptr IDirect3DSurface9
        COM_MTD_STD SetDepthStencilSurface, ptr IDirect3DSurface9
        COM_MTD_STD GetDepthStencilSurface, ptr ptr IDirect3DSurface9
        COM_MTD_STD BeginScene
        COM_MTD_STD EndScene
        COM_MTD_STD Clear, DWORD, ptr D3DRECT, DWORD, D3DCOLOR, REAL4, DWORD
        COM_MTD_STD SetTransform, D3DTRANSFORMSTATETYPE, ptr D3DMATRIX
        COM_MTD_STD GetTransform, D3DTRANSFORMSTATETYPE, ptr D3DMATRIX
        COM_MTD_STD MultiplyTransform, D3DTRANSFORMSTATETYPE, ptr D3DMATRIX
        COM_MTD_STD SetViewport, ptr D3DVIEWPORT9
        COM_MTD_STD GetViewport, ptr D3DVIEWPORT9
        COM_MTD_STD SetMaterial, ptr D3DMATERIAL9
        COM_MTD_STD GetMaterial, ptr D3DMATERIAL9
        COM_MTD_STD SetLight, DWORD, ptr D3DLIGHT9
        COM_MTD_STD GetLight, DWORD, ptr D3DLIGHT9
        COM_MTD_STD LightEnable, DWORD, BOOL
        COM_MTD_STD GetLightEnable, DWORD, ptr BOOL
        COM_MTD_STD SetClipPlane, DWORD, ptr REAL4
        COM_MTD_STD GetClipPlane, DWORD, ptr REAL4
        COM_MTD_STD SetRenderState, D3DRENDERSTATETYPE, DWORD
        COM_MTD_STD GetRenderState, D3DRENDERSTATETYPE, ptr DWORD
        COM_MTD_STD CreateStateBlock, D3DSTATEBLOCKTYPE, ptr ptr IDirect3DStateBlock9
        COM_MTD_STD BeginStateBlock
        COM_MTD_STD EndStateBlock, ptr ptr IDirect3DStateBlock9
        COM_MTD_STD SetClipStatus, ptr D3DCLIPSTATUS9
        COM_MTD_STD GetClipStatus, ptr D3DCLIPSTATUS9
        COM_MTD_STD GetTexture, DWORD, ptr ptr IDirect3DBaseTexture9
        COM_MTD_STD SetTexture, DWORD, ptr IDirect3DBaseTexture9
        COM_MTD_STD GetTextureStageState, DWORD, D3DTEXTURESTAGESTATETYPE, ptr DWORD
        COM_MTD_STD SetTextureStageState, DWORD, D3DTEXTURESTAGESTATETYPE, DWORD
        COM_MTD_STD GetSamplerState, DWORD, D3DSAMPLERSTATETYPE, ptr DWORD
        COM_MTD_STD SetSamplerState, DWORD, D3DSAMPLERSTATETYPE, DWORD
        COM_MTD_STD ValidateDevice, ptr DWORD
        COM_MTD_STD SetPaletteEntries, UINT, ptr PALETTEENTRY
        COM_MTD_STD GetPaletteEntries, UINT, ptr PALETTEENTRY
        COM_MTD_STD SetCurrentTexturePalette, UINT
        COM_MTD_STD GetCurrentTexturePalette, ptr UINT
        COM_MTD_STD SetScissorRect, ptr RECT
        COM_MTD_STD GetScissorRect, ptr RECT
        COM_MTD_STD SetSoftwareVertexProcessing, BOOL
        COM_MTD_STD GetSoftwareVertexProcessing
        COM_MTD_STD SetNPatchMode, REAL4
        COM_MTD_STD GetNPatchMode
        COM_MTD_STD DrawPrimitive, D3DPRIMITIVETYPE, UINT, UINT
        COM_MTD_STD DrawIndexedPrimitive, D3DPRIMITIVETYPE, INT, UINT, UINT, UINT, UINT
        COM_MTD_STD DrawPrimitiveUP, D3DPRIMITIVETYPE, UINT, ptr, UINT
        COM_MTD_STD DrawIndexedPrimitiveUP, D3DPRIMITIVETYPE, UINT, UINT, UINT, ptr, D3DFORMAT, ptr, UINT
        COM_MTD_STD ProcessVertices, UINT, UINT, UINT, ptr IDirect3DVertexBuffer9, ptr IDirect3DVertexDeclaration9, DWORD
        COM_MTD_STD CreateVertexDeclaration, ptr D3DVERTEXELEMENT9, ptr ptr IDirect3DVertexDeclaration9
        COM_MTD_STD SetVertexDeclaration, ptr IDirect3DVertexDeclaration9
        COM_MTD_STD GetVertexDeclaration, ptr ptr IDirect3DVertexDeclaration9
        COM_MTD_STD SetFVF, DWORD
        COM_MTD_STD GetFVF, ptr DWORD
        COM_MTD_STD CreateVertexShader, ptr DWORD, ptr ptr IDirect3DVertexShader9
        COM_MTD_STD SetVertexShader, ptr IDirect3DVertexShader9
        COM_MTD_STD GetVertexShader, ptr ptr IDirect3DVertexShader9
        COM_MTD_STD SetVertexShaderConstantF, UINT, ptr REAL4, UINT
        COM_MTD_STD GetVertexShaderConstantF, UINT, ptr REAL4, UINT
        COM_MTD_STD SetVertexShaderConstantI, UINT, ptr SDWORD, UINT
        COM_MTD_STD GetVertexShaderConstantI, UINT, ptr SDWORD, UINT
        COM_MTD_STD SetVertexShaderConstantB, UINT, ptr BOOL, UINT
        COM_MTD_STD GetVertexShaderConstantB, UINT, ptr BOOL, UINT
        COM_MTD_STD SetStreamSource, UINT, ptr IDirect3DVertexBuffer9, UINT, UINT
        COM_MTD_STD GetStreamSource, UINT, ptr ptr IDirect3DVertexBuffer9, ptr UINT, ptr UINT
        COM_MTD_STD SetStreamSourceFreq, UINT, UINT
        COM_MTD_STD GetStreamSourceFreq, UINT, ptr UINT
        COM_MTD_STD SetIndices, ptr IDirect3DIndexBuffer9
        COM_MTD_STD GetIndices, ptr ptr IDirect3DIndexBuffer9
        COM_MTD_STD CreatePixelShader, ptr DWORD, ptr ptr IDirect3DPixelShader9
        COM_MTD_STD SetPixelShader, ptr IDirect3DPixelShader9
        COM_MTD_STD GetPixelShader, ptr ptr IDirect3DPixelShader9
        COM_MTD_STD SetPixelShaderConstantF, UINT, ptr REAL4, UINT
        COM_MTD_STD GetPixelShaderConstantF, UINT, ptr REAL4, UINT
        COM_MTD_STD SetPixelShaderConstantI, UINT, ptr SDWORD, UINT
        COM_MTD_STD GetPixelShaderConstantI, UINT, ptr SDWORD, UINT
        COM_MTD_STD SetPixelShaderConstantB, UINT, ptr BOOL, UINT
        COM_MTD_STD GetPixelShaderConstantB, UINT, ptr BOOL, UINT
        COM_MTD_STD DrawRectPatch, UINT, ptr REAL4, ptr D3DRECTPATCH_INFO
        COM_MTD_STD DrawTriPatch, UINT, ptr REAL4, ptr D3DTRIPATCH_INFO
        COM_MTD_STD DeletePatch, UINT
        COM_MTD_STD CreateQuery, D3DQUERYTYPE, ptr ptr IDirect3DQuery9
      COM_INTERFACE_END

      LPDIRECT3DDEVICE9 typedef ptr IDirect3DDevice9
      PDIRECT3DDEVICE9 typedef ptr IDirect3DDevice9
      IDirect3DDevice9_QueryInterface macro p, a, b
        .err <IDirect3DDevice9_QueryInterface: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_AddRef macro p
        .err <IDirect3DDevice9_AddRef: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_Release macro p
        .err <IDirect3DDevice9_Release: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_TestCooperativeLevel macro p
        .err <IDirect3DDevice9_TestCooperativeLevel: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetAvailableTextureMem macro p
        .err <IDirect3DDevice9_GetAvailableTextureMem: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_EvictManagedResources macro p
        .err <IDirect3DDevice9_EvictManagedResources: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetDirect3D macro p, a
        .err <IDirect3DDevice9_GetDirect3D: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetDeviceCaps macro p, a
        .err <IDirect3DDevice9_GetDeviceCaps: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetDisplayMode macro p, a, b
        .err <IDirect3DDevice9_GetDisplayMode: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetCreationParameters macro p, a
        .err <IDirect3DDevice9_GetCreationParameters: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetCursorProperties macro p, a, b, c_
        .err <IDirect3DDevice9_SetCursorProperties: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetCursorPosition macro p, a, b, c_
        .err <IDirect3DDevice9_SetCursorPosition: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_ShowCursor macro p, a
        .err <IDirect3DDevice9_ShowCursor: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_CreateAdditionalSwapChain macro p, a, b
        .err <IDirect3DDevice9_CreateAdditionalSwapChain: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetSwapChain macro p, a, b
        .err <IDirect3DDevice9_GetSwapChain: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetNumberOfSwapChains macro p
        .err <IDirect3DDevice9_GetNumberOfSwapChains: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_Reset macro p, a
        .err <IDirect3DDevice9_Reset: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_Present macro p, a, b, c_, d
        .err <IDirect3DDevice9_Present: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetBackBuffer macro p, a, b, c_, d
        .err <IDirect3DDevice9_GetBackBuffer: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetRasterStatus macro p, a, b
        .err <IDirect3DDevice9_GetRasterStatus: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetDialogBoxMode macro p, a
        .err <IDirect3DDevice9_SetDialogBoxMode: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetGammaRamp macro p, a, b, c_
        .err <IDirect3DDevice9_SetGammaRamp: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetGammaRamp macro p, a, b
        .err <IDirect3DDevice9_GetGammaRamp: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_CreateTexture macro p, a, b, c_, d, e, f, g, h
        .err <IDirect3DDevice9_CreateTexture: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_CreateVolumeTexture macro p, a, b, c_, d, e, f, g, h, i
        .err <IDirect3DDevice9_CreateVolumeTexture: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_CreateCubeTexture macro p, a, b, c_, d, e, f, g
        .err <IDirect3DDevice9_CreateCubeTexture: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_CreateVertexBuffer macro p, a, b, c_, d, e, f
        .err <IDirect3DDevice9_CreateVertexBuffer: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_CreateIndexBuffer macro p, a, b, c_, d, e, f
        .err <IDirect3DDevice9_CreateIndexBuffer: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_CreateRenderTarget macro p, a, b, c_, d, e, f, g, h
        .err <IDirect3DDevice9_CreateRenderTarget: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_CreateDepthStencilSurface macro p, a, b, c_, d, e, f, g, h
        .err <IDirect3DDevice9_CreateDepthStencilSurface: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_UpdateSurface macro p, a, b, c_, d
        .err <IDirect3DDevice9_UpdateSurface: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_UpdateTexture macro p, a, b
        .err <IDirect3DDevice9_UpdateTexture: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetRenderTargetData macro p, a, b
        .err <IDirect3DDevice9_GetRenderTargetData: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetFrontBufferData macro p, a, b
        .err <IDirect3DDevice9_GetFrontBufferData: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_StretchRect macro p, a, b, c_, d, e
        .err <IDirect3DDevice9_StretchRect: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_ColorFill macro p, a, b, c_
        .err <IDirect3DDevice9_ColorFill: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_CreateOffscreenPlainSurface macro p, a, b, c_, d, e, f
        .err <IDirect3DDevice9_CreateOffscreenPlainSurface: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetRenderTarget macro p, a, b
        .err <IDirect3DDevice9_SetRenderTarget: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetRenderTarget macro p, a, b
        .err <IDirect3DDevice9_GetRenderTarget: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetDepthStencilSurface macro p, a
        .err <IDirect3DDevice9_SetDepthStencilSurface: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetDepthStencilSurface macro p, a
        .err <IDirect3DDevice9_GetDepthStencilSurface: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_BeginScene macro p
        .err <IDirect3DDevice9_BeginScene: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_EndScene macro p
        .err <IDirect3DDevice9_EndScene: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_Clear macro p, a, b, c_, d, e, f
        .err <IDirect3DDevice9_Clear: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetTransform macro p, a, b
        .err <IDirect3DDevice9_SetTransform: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetTransform macro p, a, b
        .err <IDirect3DDevice9_GetTransform: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_MultiplyTransform macro p, a, b
        .err <IDirect3DDevice9_MultiplyTransform: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetViewport macro p, a
        .err <IDirect3DDevice9_SetViewport: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetViewport macro p, a
        .err <IDirect3DDevice9_GetViewport: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetMaterial macro p, a
        .err <IDirect3DDevice9_SetMaterial: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetMaterial macro p, a
        .err <IDirect3DDevice9_GetMaterial: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetLight macro p, a, b
        .err <IDirect3DDevice9_SetLight: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetLight macro p, a, b
        .err <IDirect3DDevice9_GetLight: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_LightEnable macro p, a, b
        .err <IDirect3DDevice9_LightEnable: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetLightEnable macro p, a, b
        .err <IDirect3DDevice9_GetLightEnable: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetClipPlane macro p, a, b
        .err <IDirect3DDevice9_SetClipPlane: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetClipPlane macro p, a, b
        .err <IDirect3DDevice9_GetClipPlane: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetRenderState macro p, a, b
        .err <IDirect3DDevice9_SetRenderState: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetRenderState macro p, a, b
        .err <IDirect3DDevice9_GetRenderState: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_CreateStateBlock macro p, a, b
        .err <IDirect3DDevice9_CreateStateBlock: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_BeginStateBlock macro p
        .err <IDirect3DDevice9_BeginStateBlock: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_EndStateBlock macro p, a
        .err <IDirect3DDevice9_EndStateBlock: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetClipStatus macro p, a
        .err <IDirect3DDevice9_SetClipStatus: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetClipStatus macro p, a
        .err <IDirect3DDevice9_GetClipStatus: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetTexture macro p, a, b
        .err <IDirect3DDevice9_GetTexture: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetTexture macro p, a, b
        .err <IDirect3DDevice9_SetTexture: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetTextureStageState macro p, a, b, c_
        .err <IDirect3DDevice9_GetTextureStageState: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetTextureStageState macro p, a, b, c_
        .err <IDirect3DDevice9_SetTextureStageState: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetSamplerState macro p, a, b, c_
        .err <IDirect3DDevice9_GetSamplerState: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetSamplerState macro p, a, b, c_
        .err <IDirect3DDevice9_SetSamplerState: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_ValidateDevice macro p, a
        .err <IDirect3DDevice9_ValidateDevice: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetPaletteEntries macro p, a, b
        .err <IDirect3DDevice9_SetPaletteEntries: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetPaletteEntries macro p, a, b
        .err <IDirect3DDevice9_GetPaletteEntries: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetCurrentTexturePalette macro p, a
        .err <IDirect3DDevice9_SetCurrentTexturePalette: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetCurrentTexturePalette macro p, a
        .err <IDirect3DDevice9_GetCurrentTexturePalette: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetScissorRect macro p, a
        .err <IDirect3DDevice9_SetScissorRect: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetScissorRect macro p, a
        .err <IDirect3DDevice9_GetScissorRect: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetSoftwareVertexProcessing macro p, a
        .err <IDirect3DDevice9_SetSoftwareVertexProcessing: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetSoftwareVertexProcessing macro p
        .err <IDirect3DDevice9_GetSoftwareVertexProcessing: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetNPatchMode macro p, a
        .err <IDirect3DDevice9_SetNPatchMode: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetNPatchMode macro p
        .err <IDirect3DDevice9_GetNPatchMode: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_DrawPrimitive macro p, a, b, c_
        .err <IDirect3DDevice9_DrawPrimitive: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_DrawIndexedPrimitive macro p, a, b, c_, d, e, f
        .err <IDirect3DDevice9_DrawIndexedPrimitive: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_DrawPrimitiveUP macro p, a, b, c_, d
        .err <IDirect3DDevice9_DrawPrimitiveUP: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_DrawIndexedPrimitiveUP macro p, a, b, c_, d, e, f, g, h
        .err <IDirect3DDevice9_DrawIndexedPrimitiveUP: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_ProcessVertices macro p, a, b, c_, d, e, f
        .err <IDirect3DDevice9_ProcessVertices: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_CreateVertexDeclaration macro p, a, b
        .err <IDirect3DDevice9_CreateVertexDeclaration: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetVertexDeclaration macro p, a
        .err <IDirect3DDevice9_SetVertexDeclaration: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetVertexDeclaration macro p, a
        .err <IDirect3DDevice9_GetVertexDeclaration: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetFVF macro p, a
        .err <IDirect3DDevice9_SetFVF: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetFVF macro p, a
        .err <IDirect3DDevice9_GetFVF: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_CreateVertexShader macro p, a, b
        .err <IDirect3DDevice9_CreateVertexShader: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetVertexShader macro p, a
        .err <IDirect3DDevice9_SetVertexShader: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetVertexShader macro p, a
        .err <IDirect3DDevice9_GetVertexShader: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetVertexShaderConstantF macro p, a, b, c_
        .err <IDirect3DDevice9_SetVertexShaderConstantF: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetVertexShaderConstantF macro p, a, b, c_
        .err <IDirect3DDevice9_GetVertexShaderConstantF: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetVertexShaderConstantI macro p, a, b, c_
        .err <IDirect3DDevice9_SetVertexShaderConstantI: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetVertexShaderConstantI macro p, a, b, c_
        .err <IDirect3DDevice9_GetVertexShaderConstantI: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetVertexShaderConstantB macro p, a, b, c_
        .err <IDirect3DDevice9_SetVertexShaderConstantB: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetVertexShaderConstantB macro p, a, b, c_
        .err <IDirect3DDevice9_GetVertexShaderConstantB: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetStreamSource macro p, a, b, c_, d
        .err <IDirect3DDevice9_SetStreamSource: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetStreamSource macro p, a, b, c_, d
        .err <IDirect3DDevice9_GetStreamSource: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetStreamSourceFreq macro p, a, b
        .err <IDirect3DDevice9_SetStreamSourceFreq: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetStreamSourceFreq macro p, a, b
        .err <IDirect3DDevice9_GetStreamSourceFreq: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetIndices macro p, a
        .err <IDirect3DDevice9_SetIndices: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetIndices macro p, a
        .err <IDirect3DDevice9_GetIndices: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_CreatePixelShader macro p, a, b
        .err <IDirect3DDevice9_CreatePixelShader: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetPixelShader macro p, a
        .err <IDirect3DDevice9_SetPixelShader: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetPixelShader macro p, a
        .err <IDirect3DDevice9_GetPixelShader: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetPixelShaderConstantF macro p, a, b, c_
        .err <IDirect3DDevice9_SetPixelShaderConstantF: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetPixelShaderConstantF macro p, a, b, c_
        .err <IDirect3DDevice9_GetPixelShaderConstantF: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetPixelShaderConstantI macro p, a, b, c_
        .err <IDirect3DDevice9_SetPixelShaderConstantI: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetPixelShaderConstantI macro p, a, b, c_
        .err <IDirect3DDevice9_GetPixelShaderConstantI: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_SetPixelShaderConstantB macro p, a, b, c_
        .err <IDirect3DDevice9_SetPixelShaderConstantB: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_GetPixelShaderConstantB macro p, a, b, c_
        .err <IDirect3DDevice9_GetPixelShaderConstantB: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_DrawRectPatch macro p, a, b, c_
        .err <IDirect3DDevice9_DrawRectPatch: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_DrawTriPatch macro p, a, b, c_
        .err <IDirect3DDevice9_DrawTriPatch: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_DeletePatch macro p, a
        .err <IDirect3DDevice9_DeletePatch: C code, not translated>
        exitm <0>
      endm
      IDirect3DDevice9_CreateQuery macro p, a, b
        .err <IDirect3DDevice9_CreateQuery: C code, not translated>
        exitm <0>
      endm
      ifndef INTERFACE
      INTERFACE equ <IDirect3DStateBlock9>
      endif
      COM_INTERFACE_BEG IDirect3DStateBlock9, IUnknown, <B07C4FE5-310D-4BA8-A23C-4F0F206F218B>
        COM_MTD_STD GetDevice, ptr ptr IDirect3DDevice9
        COM_MTD_STD Capture
        COM_MTD_STD Apply
      COM_INTERFACE_END

      LPDIRECT3DSTATEBLOCK9 typedef ptr IDirect3DStateBlock9
      PDIRECT3DSTATEBLOCK9 typedef ptr IDirect3DStateBlock9
      IDirect3DStateBlock9_QueryInterface macro p, a, b
        .err <IDirect3DStateBlock9_QueryInterface: C code, not translated>
        exitm <0>
      endm
      IDirect3DStateBlock9_AddRef macro p
        .err <IDirect3DStateBlock9_AddRef: C code, not translated>
        exitm <0>
      endm
      IDirect3DStateBlock9_Release macro p
        .err <IDirect3DStateBlock9_Release: C code, not translated>
        exitm <0>
      endm
      IDirect3DStateBlock9_GetDevice macro p, a
        .err <IDirect3DStateBlock9_GetDevice: C code, not translated>
        exitm <0>
      endm
      IDirect3DStateBlock9_Capture macro p
        .err <IDirect3DStateBlock9_Capture: C code, not translated>
        exitm <0>
      endm
      IDirect3DStateBlock9_Apply macro p
        .err <IDirect3DStateBlock9_Apply: C code, not translated>
        exitm <0>
      endm
      ifndef INTERFACE
      INTERFACE equ <IDirect3DSwapChain9>
      endif
      COM_INTERFACE_BEG IDirect3DSwapChain9, IUnknown, <794950F2-ADFC-458A-905E-10A10B0B503B>
        COM_MTD_STD Present, ptr RECT, ptr RECT, HWND, ptr RGNDATA, DWORD
        COM_MTD_STD GetFrontBufferData, ptr IDirect3DSurface9
        COM_MTD_STD GetBackBuffer, UINT, D3DBACKBUFFER_TYPE, ptr ptr IDirect3DSurface9
        COM_MTD_STD GetRasterStatus, ptr D3DRASTER_STATUS
        COM_MTD_STD GetDisplayMode, ptr D3DDISPLAYMODE
        COM_MTD_STD GetDevice, ptr ptr IDirect3DDevice9
        COM_MTD_STD GetPresentParameters, ptr D3DPRESENT_PARAMETERS
      COM_INTERFACE_END

      LPDIRECT3DSWAPCHAIN9 typedef ptr IDirect3DSwapChain9
      PDIRECT3DSWAPCHAIN9 typedef ptr IDirect3DSwapChain9
      IDirect3DSwapChain9_QueryInterface macro p, a, b
        .err <IDirect3DSwapChain9_QueryInterface: C code, not translated>
        exitm <0>
      endm
      IDirect3DSwapChain9_AddRef macro p
        .err <IDirect3DSwapChain9_AddRef: C code, not translated>
        exitm <0>
      endm
      IDirect3DSwapChain9_Release macro p
        .err <IDirect3DSwapChain9_Release: C code, not translated>
        exitm <0>
      endm
      IDirect3DSwapChain9_Present macro p, a, b, c_, d, e
        .err <IDirect3DSwapChain9_Present: C code, not translated>
        exitm <0>
      endm
      IDirect3DSwapChain9_GetFrontBufferData macro p, a
        .err <IDirect3DSwapChain9_GetFrontBufferData: C code, not translated>
        exitm <0>
      endm
      IDirect3DSwapChain9_GetBackBuffer macro p, a, b, c_
        .err <IDirect3DSwapChain9_GetBackBuffer: C code, not translated>
        exitm <0>
      endm
      IDirect3DSwapChain9_GetRasterStatus macro p, a
        .err <IDirect3DSwapChain9_GetRasterStatus: C code, not translated>
        exitm <0>
      endm
      IDirect3DSwapChain9_GetDisplayMode macro p, a
        .err <IDirect3DSwapChain9_GetDisplayMode: C code, not translated>
        exitm <0>
      endm
      IDirect3DSwapChain9_GetDevice macro p, a
        .err <IDirect3DSwapChain9_GetDevice: C code, not translated>
        exitm <0>
      endm
      IDirect3DSwapChain9_GetPresentParameters macro p, a
        .err <IDirect3DSwapChain9_GetPresentParameters: C code, not translated>
        exitm <0>
      endm
      ifndef INTERFACE
      INTERFACE equ <IDirect3DResource9>
      endif
      COM_INTERFACE_BEG IDirect3DResource9, IUnknown, <05EEC05D-8F7D-4362-B999-D1BAF357C704>
        COM_MTD_STD GetDevice, ptr ptr IDirect3DDevice9
        COM_MTD_STD SetPrivateData, REFGUID, ptr, DWORD, DWORD
        COM_MTD_STD GetPrivateData, REFGUID, ptr, ptr DWORD
        COM_MTD_STD FreePrivateData, REFGUID
        COM_MTD_STD SetPriority, DWORD
        COM_MTD_STD GetPriority
        COM_MTD_STD PreLoad
        COM_MTD_STD GetType
      COM_INTERFACE_END

      LPDIRECT3DRESOURCE9 typedef ptr IDirect3DResource9
      PDIRECT3DRESOURCE9 typedef ptr IDirect3DResource9
      IDirect3DResource9_QueryInterface macro p, a, b
        .err <IDirect3DResource9_QueryInterface: C code, not translated>
        exitm <0>
      endm
      IDirect3DResource9_AddRef macro p
        .err <IDirect3DResource9_AddRef: C code, not translated>
        exitm <0>
      endm
      IDirect3DResource9_Release macro p
        .err <IDirect3DResource9_Release: C code, not translated>
        exitm <0>
      endm
      IDirect3DResource9_GetDevice macro p, a
        .err <IDirect3DResource9_GetDevice: C code, not translated>
        exitm <0>
      endm
      IDirect3DResource9_SetPrivateData macro p, a, b, c_, d
        .err <IDirect3DResource9_SetPrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DResource9_GetPrivateData macro p, a, b, c_
        .err <IDirect3DResource9_GetPrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DResource9_FreePrivateData macro p, a
        .err <IDirect3DResource9_FreePrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DResource9_SetPriority macro p, a
        .err <IDirect3DResource9_SetPriority: C code, not translated>
        exitm <0>
      endm
      IDirect3DResource9_GetPriority macro p
        .err <IDirect3DResource9_GetPriority: C code, not translated>
        exitm <0>
      endm
      IDirect3DResource9_PreLoad macro p
        .err <IDirect3DResource9_PreLoad: C code, not translated>
        exitm <0>
      endm
      IDirect3DResource9_GetType macro p
        .err <IDirect3DResource9_GetType: C code, not translated>
        exitm <0>
      endm
      ifndef INTERFACE
      INTERFACE equ <IDirect3DVertexDeclaration9>
      endif
      COM_INTERFACE_BEG IDirect3DVertexDeclaration9, IUnknown, <DD13C59C-36FA-4098-A8FB-C7ED39DC8546>
        COM_MTD_STD GetDevice, ptr ptr IDirect3DDevice9
        COM_MTD_STD GetDeclaration, ptr D3DVERTEXELEMENT9, ptr UINT
      COM_INTERFACE_END

      LPDIRECT3DVERTEXDECLARATION9 typedef ptr IDirect3DVertexDeclaration9
      PDIRECT3DVERTEXDECLARATION9 typedef ptr IDirect3DVertexDeclaration9
      IDirect3DVertexDeclaration9_QueryInterface macro p, a, b
        .err <IDirect3DVertexDeclaration9_QueryInterface: C code, not translated>
        exitm <0>
      endm
      IDirect3DVertexDeclaration9_AddRef macro p
        .err <IDirect3DVertexDeclaration9_AddRef: C code, not translated>
        exitm <0>
      endm
      IDirect3DVertexDeclaration9_Release macro p
        .err <IDirect3DVertexDeclaration9_Release: C code, not translated>
        exitm <0>
      endm
      IDirect3DVertexDeclaration9_GetDevice macro p, a
        .err <IDirect3DVertexDeclaration9_GetDevice: C code, not translated>
        exitm <0>
      endm
      IDirect3DVertexDeclaration9_GetDeclaration macro p, a, b
        .err <IDirect3DVertexDeclaration9_GetDeclaration: C code, not translated>
        exitm <0>
      endm
      ifndef INTERFACE
      INTERFACE equ <IDirect3DVertexShader9>
      endif
      COM_INTERFACE_BEG IDirect3DVertexShader9, IUnknown, <EFC5557E-6265-4613-8A94-43857889EB36>
        COM_MTD_STD GetDevice, ptr ptr IDirect3DDevice9
        COM_MTD_STD GetFunction, ptr, ptr UINT
      COM_INTERFACE_END

      LPDIRECT3DVERTEXSHADER9 typedef ptr IDirect3DVertexShader9
      PDIRECT3DVERTEXSHADER9 typedef ptr IDirect3DVertexShader9
      IDirect3DVertexShader9_QueryInterface macro p, a, b
        .err <IDirect3DVertexShader9_QueryInterface: C code, not translated>
        exitm <0>
      endm
      IDirect3DVertexShader9_AddRef macro p
        .err <IDirect3DVertexShader9_AddRef: C code, not translated>
        exitm <0>
      endm
      IDirect3DVertexShader9_Release macro p
        .err <IDirect3DVertexShader9_Release: C code, not translated>
        exitm <0>
      endm
      IDirect3DVertexShader9_GetDevice macro p, a
        .err <IDirect3DVertexShader9_GetDevice: C code, not translated>
        exitm <0>
      endm
      IDirect3DVertexShader9_GetFunction macro p, a, b
        .err <IDirect3DVertexShader9_GetFunction: C code, not translated>
        exitm <0>
      endm
      ifndef INTERFACE
      INTERFACE equ <IDirect3DPixelShader9>
      endif
      COM_INTERFACE_BEG IDirect3DPixelShader9, IUnknown, <6D3BDBDC-5B02-4415-B852-CE5E8BCCB289>
        COM_MTD_STD GetDevice, ptr ptr IDirect3DDevice9
        COM_MTD_STD GetFunction, ptr, ptr UINT
      COM_INTERFACE_END

      LPDIRECT3DPIXELSHADER9 typedef ptr IDirect3DPixelShader9
      PDIRECT3DPIXELSHADER9 typedef ptr IDirect3DPixelShader9
      IDirect3DPixelShader9_QueryInterface macro p, a, b
        .err <IDirect3DPixelShader9_QueryInterface: C code, not translated>
        exitm <0>
      endm
      IDirect3DPixelShader9_AddRef macro p
        .err <IDirect3DPixelShader9_AddRef: C code, not translated>
        exitm <0>
      endm
      IDirect3DPixelShader9_Release macro p
        .err <IDirect3DPixelShader9_Release: C code, not translated>
        exitm <0>
      endm
      IDirect3DPixelShader9_GetDevice macro p, a
        .err <IDirect3DPixelShader9_GetDevice: C code, not translated>
        exitm <0>
      endm
      IDirect3DPixelShader9_GetFunction macro p, a, b
        .err <IDirect3DPixelShader9_GetFunction: C code, not translated>
        exitm <0>
      endm
      ifndef INTERFACE
      INTERFACE equ <IDirect3DBaseTexture9>
      endif
      COM_INTERFACE_BEG IDirect3DBaseTexture9, IDirect3DResource9, <580CA87E-1D3C-4D54-991D-B7D3E3C298CE>
        COM_MTD_STD SetLOD, DWORD
        COM_MTD_STD GetLOD
        COM_MTD_STD GetLevelCount
        COM_MTD_STD SetAutoGenFilterType, D3DTEXTUREFILTERTYPE
        COM_MTD_STD GetAutoGenFilterType
        COM_MTD_STD GenerateMipSubLevels
      COM_INTERFACE_END

      LPDIRECT3DBASETEXTURE9 typedef ptr IDirect3DBaseTexture9
      PDIRECT3DBASETEXTURE9 typedef ptr IDirect3DBaseTexture9
      IDirect3DBaseTexture9_QueryInterface macro p, a, b
        .err <IDirect3DBaseTexture9_QueryInterface: C code, not translated>
        exitm <0>
      endm
      IDirect3DBaseTexture9_AddRef macro p
        .err <IDirect3DBaseTexture9_AddRef: C code, not translated>
        exitm <0>
      endm
      IDirect3DBaseTexture9_Release macro p
        .err <IDirect3DBaseTexture9_Release: C code, not translated>
        exitm <0>
      endm
      IDirect3DBaseTexture9_GetDevice macro p, a
        .err <IDirect3DBaseTexture9_GetDevice: C code, not translated>
        exitm <0>
      endm
      IDirect3DBaseTexture9_SetPrivateData macro p, a, b, c_, d
        .err <IDirect3DBaseTexture9_SetPrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DBaseTexture9_GetPrivateData macro p, a, b, c_
        .err <IDirect3DBaseTexture9_GetPrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DBaseTexture9_FreePrivateData macro p, a
        .err <IDirect3DBaseTexture9_FreePrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DBaseTexture9_SetPriority macro p, a
        .err <IDirect3DBaseTexture9_SetPriority: C code, not translated>
        exitm <0>
      endm
      IDirect3DBaseTexture9_GetPriority macro p
        .err <IDirect3DBaseTexture9_GetPriority: C code, not translated>
        exitm <0>
      endm
      IDirect3DBaseTexture9_PreLoad macro p
        .err <IDirect3DBaseTexture9_PreLoad: C code, not translated>
        exitm <0>
      endm
      IDirect3DBaseTexture9_GetType macro p
        .err <IDirect3DBaseTexture9_GetType: C code, not translated>
        exitm <0>
      endm
      IDirect3DBaseTexture9_SetLOD macro p, a
        .err <IDirect3DBaseTexture9_SetLOD: C code, not translated>
        exitm <0>
      endm
      IDirect3DBaseTexture9_GetLOD macro p
        .err <IDirect3DBaseTexture9_GetLOD: C code, not translated>
        exitm <0>
      endm
      IDirect3DBaseTexture9_GetLevelCount macro p
        .err <IDirect3DBaseTexture9_GetLevelCount: C code, not translated>
        exitm <0>
      endm
      IDirect3DBaseTexture9_SetAutoGenFilterType macro p, a
        .err <IDirect3DBaseTexture9_SetAutoGenFilterType: C code, not translated>
        exitm <0>
      endm
      IDirect3DBaseTexture9_GetAutoGenFilterType macro p
        .err <IDirect3DBaseTexture9_GetAutoGenFilterType: C code, not translated>
        exitm <0>
      endm
      IDirect3DBaseTexture9_GenerateMipSubLevels macro p
        .err <IDirect3DBaseTexture9_GenerateMipSubLevels: C code, not translated>
        exitm <0>
      endm
      ifndef INTERFACE
      INTERFACE equ <IDirect3DTexture9>
      endif
      COM_INTERFACE_BEG IDirect3DTexture9, IDirect3DBaseTexture9, <85C31227-3DE5-4F00-9B3A-F11AC38C18B5>
        COM_MTD_STD GetLevelDesc, UINT, ptr D3DSURFACE_DESC
        COM_MTD_STD GetSurfaceLevel, UINT, ptr ptr IDirect3DSurface9
        COM_MTD_STD LockRect, UINT, ptr D3DLOCKED_RECT, ptr RECT, DWORD
        COM_MTD_STD UnlockRect, UINT
        COM_MTD_STD AddDirtyRect, ptr RECT
      COM_INTERFACE_END

      LPDIRECT3DTEXTURE9 typedef ptr IDirect3DTexture9
      PDIRECT3DTEXTURE9 typedef ptr IDirect3DTexture9
      IDirect3DTexture9_QueryInterface macro p, a, b
        .err <IDirect3DTexture9_QueryInterface: C code, not translated>
        exitm <0>
      endm
      IDirect3DTexture9_AddRef macro p
        .err <IDirect3DTexture9_AddRef: C code, not translated>
        exitm <0>
      endm
      IDirect3DTexture9_Release macro p
        .err <IDirect3DTexture9_Release: C code, not translated>
        exitm <0>
      endm
      IDirect3DTexture9_GetDevice macro p, a
        .err <IDirect3DTexture9_GetDevice: C code, not translated>
        exitm <0>
      endm
      IDirect3DTexture9_SetPrivateData macro p, a, b, c_, d
        .err <IDirect3DTexture9_SetPrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DTexture9_GetPrivateData macro p, a, b, c_
        .err <IDirect3DTexture9_GetPrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DTexture9_FreePrivateData macro p, a
        .err <IDirect3DTexture9_FreePrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DTexture9_SetPriority macro p, a
        .err <IDirect3DTexture9_SetPriority: C code, not translated>
        exitm <0>
      endm
      IDirect3DTexture9_GetPriority macro p
        .err <IDirect3DTexture9_GetPriority: C code, not translated>
        exitm <0>
      endm
      IDirect3DTexture9_PreLoad macro p
        .err <IDirect3DTexture9_PreLoad: C code, not translated>
        exitm <0>
      endm
      IDirect3DTexture9_GetType macro p
        .err <IDirect3DTexture9_GetType: C code, not translated>
        exitm <0>
      endm
      IDirect3DTexture9_SetLOD macro p, a
        .err <IDirect3DTexture9_SetLOD: C code, not translated>
        exitm <0>
      endm
      IDirect3DTexture9_GetLOD macro p
        .err <IDirect3DTexture9_GetLOD: C code, not translated>
        exitm <0>
      endm
      IDirect3DTexture9_GetLevelCount macro p
        .err <IDirect3DTexture9_GetLevelCount: C code, not translated>
        exitm <0>
      endm
      IDirect3DTexture9_SetAutoGenFilterType macro p, a
        .err <IDirect3DTexture9_SetAutoGenFilterType: C code, not translated>
        exitm <0>
      endm
      IDirect3DTexture9_GetAutoGenFilterType macro p
        .err <IDirect3DTexture9_GetAutoGenFilterType: C code, not translated>
        exitm <0>
      endm
      IDirect3DTexture9_GenerateMipSubLevels macro p
        .err <IDirect3DTexture9_GenerateMipSubLevels: C code, not translated>
        exitm <0>
      endm
      IDirect3DTexture9_GetLevelDesc macro p, a, b
        .err <IDirect3DTexture9_GetLevelDesc: C code, not translated>
        exitm <0>
      endm
      IDirect3DTexture9_GetSurfaceLevel macro p, a, b
        .err <IDirect3DTexture9_GetSurfaceLevel: C code, not translated>
        exitm <0>
      endm
      IDirect3DTexture9_LockRect macro p, a, b, c_, d
        .err <IDirect3DTexture9_LockRect: C code, not translated>
        exitm <0>
      endm
      IDirect3DTexture9_UnlockRect macro p, a
        .err <IDirect3DTexture9_UnlockRect: C code, not translated>
        exitm <0>
      endm
      IDirect3DTexture9_AddDirtyRect macro p, a
        .err <IDirect3DTexture9_AddDirtyRect: C code, not translated>
        exitm <0>
      endm
      ifndef INTERFACE
      INTERFACE equ <IDirect3DVolumeTexture9>
      endif
      COM_INTERFACE_BEG IDirect3DVolumeTexture9, IDirect3DBaseTexture9, <2518526C-E789-4111-A7B9-47EF328D13E6>
        COM_MTD_STD GetLevelDesc, UINT, ptr D3DVOLUME_DESC
        COM_MTD_STD GetVolumeLevel, UINT, ptr ptr IDirect3DVolume9
        COM_MTD_STD LockBox, UINT, ptr D3DLOCKED_BOX, ptr D3DBOX, DWORD
        COM_MTD_STD UnlockBox, UINT
        COM_MTD_STD AddDirtyBox, ptr D3DBOX
      COM_INTERFACE_END

      LPDIRECT3DVOLUMETEXTURE9 typedef ptr IDirect3DVolumeTexture9
      PDIRECT3DVOLUMETEXTURE9 typedef ptr IDirect3DVolumeTexture9
      IDirect3DVolumeTexture9_QueryInterface macro p, a, b
        .err <IDirect3DVolumeTexture9_QueryInterface: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolumeTexture9_AddRef macro p
        .err <IDirect3DVolumeTexture9_AddRef: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolumeTexture9_Release macro p
        .err <IDirect3DVolumeTexture9_Release: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolumeTexture9_GetDevice macro p, a
        .err <IDirect3DVolumeTexture9_GetDevice: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolumeTexture9_SetPrivateData macro p, a, b, c_, d
        .err <IDirect3DVolumeTexture9_SetPrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolumeTexture9_GetPrivateData macro p, a, b, c_
        .err <IDirect3DVolumeTexture9_GetPrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolumeTexture9_FreePrivateData macro p, a
        .err <IDirect3DVolumeTexture9_FreePrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolumeTexture9_SetPriority macro p, a
        .err <IDirect3DVolumeTexture9_SetPriority: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolumeTexture9_GetPriority macro p
        .err <IDirect3DVolumeTexture9_GetPriority: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolumeTexture9_PreLoad macro p
        .err <IDirect3DVolumeTexture9_PreLoad: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolumeTexture9_GetType macro p
        .err <IDirect3DVolumeTexture9_GetType: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolumeTexture9_SetLOD macro p, a
        .err <IDirect3DVolumeTexture9_SetLOD: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolumeTexture9_GetLOD macro p
        .err <IDirect3DVolumeTexture9_GetLOD: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolumeTexture9_GetLevelCount macro p
        .err <IDirect3DVolumeTexture9_GetLevelCount: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolumeTexture9_SetAutoGenFilterType macro p, a
        .err <IDirect3DVolumeTexture9_SetAutoGenFilterType: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolumeTexture9_GetAutoGenFilterType macro p
        .err <IDirect3DVolumeTexture9_GetAutoGenFilterType: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolumeTexture9_GenerateMipSubLevels macro p
        .err <IDirect3DVolumeTexture9_GenerateMipSubLevels: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolumeTexture9_GetLevelDesc macro p, a, b
        .err <IDirect3DVolumeTexture9_GetLevelDesc: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolumeTexture9_GetVolumeLevel macro p, a, b
        .err <IDirect3DVolumeTexture9_GetVolumeLevel: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolumeTexture9_LockBox macro p, a, b, c_, d
        .err <IDirect3DVolumeTexture9_LockBox: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolumeTexture9_UnlockBox macro p, a
        .err <IDirect3DVolumeTexture9_UnlockBox: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolumeTexture9_AddDirtyBox macro p, a
        .err <IDirect3DVolumeTexture9_AddDirtyBox: C code, not translated>
        exitm <0>
      endm
      ifndef INTERFACE
      INTERFACE equ <IDirect3DCubeTexture9>
      endif
      COM_INTERFACE_BEG IDirect3DCubeTexture9, IDirect3DBaseTexture9, <FFF32F81-D953-473A-9223-93D652ABA93F>
        COM_MTD_STD GetLevelDesc, UINT, ptr D3DSURFACE_DESC
        COM_MTD_STD GetCubeMapSurface, D3DCUBEMAP_FACES, UINT, ptr ptr IDirect3DSurface9
        COM_MTD_STD LockRect, D3DCUBEMAP_FACES, UINT, ptr D3DLOCKED_RECT, ptr RECT, DWORD
        COM_MTD_STD UnlockRect, D3DCUBEMAP_FACES, UINT
        COM_MTD_STD AddDirtyRect, D3DCUBEMAP_FACES, ptr RECT
      COM_INTERFACE_END

      LPDIRECT3DCUBETEXTURE9 typedef ptr IDirect3DCubeTexture9
      PDIRECT3DCUBETEXTURE9 typedef ptr IDirect3DCubeTexture9
      IDirect3DCubeTexture9_QueryInterface macro p, a, b
        .err <IDirect3DCubeTexture9_QueryInterface: C code, not translated>
        exitm <0>
      endm
      IDirect3DCubeTexture9_AddRef macro p
        .err <IDirect3DCubeTexture9_AddRef: C code, not translated>
        exitm <0>
      endm
      IDirect3DCubeTexture9_Release macro p
        .err <IDirect3DCubeTexture9_Release: C code, not translated>
        exitm <0>
      endm
      IDirect3DCubeTexture9_GetDevice macro p, a
        .err <IDirect3DCubeTexture9_GetDevice: C code, not translated>
        exitm <0>
      endm
      IDirect3DCubeTexture9_SetPrivateData macro p, a, b, c_, d
        .err <IDirect3DCubeTexture9_SetPrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DCubeTexture9_GetPrivateData macro p, a, b, c_
        .err <IDirect3DCubeTexture9_GetPrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DCubeTexture9_FreePrivateData macro p, a
        .err <IDirect3DCubeTexture9_FreePrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DCubeTexture9_SetPriority macro p, a
        .err <IDirect3DCubeTexture9_SetPriority: C code, not translated>
        exitm <0>
      endm
      IDirect3DCubeTexture9_GetPriority macro p
        .err <IDirect3DCubeTexture9_GetPriority: C code, not translated>
        exitm <0>
      endm
      IDirect3DCubeTexture9_PreLoad macro p
        .err <IDirect3DCubeTexture9_PreLoad: C code, not translated>
        exitm <0>
      endm
      IDirect3DCubeTexture9_GetType macro p
        .err <IDirect3DCubeTexture9_GetType: C code, not translated>
        exitm <0>
      endm
      IDirect3DCubeTexture9_SetLOD macro p, a
        .err <IDirect3DCubeTexture9_SetLOD: C code, not translated>
        exitm <0>
      endm
      IDirect3DCubeTexture9_GetLOD macro p
        .err <IDirect3DCubeTexture9_GetLOD: C code, not translated>
        exitm <0>
      endm
      IDirect3DCubeTexture9_GetLevelCount macro p
        .err <IDirect3DCubeTexture9_GetLevelCount: C code, not translated>
        exitm <0>
      endm
      IDirect3DCubeTexture9_SetAutoGenFilterType macro p, a
        .err <IDirect3DCubeTexture9_SetAutoGenFilterType: C code, not translated>
        exitm <0>
      endm
      IDirect3DCubeTexture9_GetAutoGenFilterType macro p
        .err <IDirect3DCubeTexture9_GetAutoGenFilterType: C code, not translated>
        exitm <0>
      endm
      IDirect3DCubeTexture9_GenerateMipSubLevels macro p
        .err <IDirect3DCubeTexture9_GenerateMipSubLevels: C code, not translated>
        exitm <0>
      endm
      IDirect3DCubeTexture9_GetLevelDesc macro p, a, b
        .err <IDirect3DCubeTexture9_GetLevelDesc: C code, not translated>
        exitm <0>
      endm
      IDirect3DCubeTexture9_GetCubeMapSurface macro p, a, b, c_
        .err <IDirect3DCubeTexture9_GetCubeMapSurface: C code, not translated>
        exitm <0>
      endm
      IDirect3DCubeTexture9_LockRect macro p, a, b, c_, d, e
        .err <IDirect3DCubeTexture9_LockRect: C code, not translated>
        exitm <0>
      endm
      IDirect3DCubeTexture9_UnlockRect macro p, a, b
        .err <IDirect3DCubeTexture9_UnlockRect: C code, not translated>
        exitm <0>
      endm
      IDirect3DCubeTexture9_AddDirtyRect macro p, a, b
        .err <IDirect3DCubeTexture9_AddDirtyRect: C code, not translated>
        exitm <0>
      endm
      ifndef INTERFACE
      INTERFACE equ <IDirect3DVertexBuffer9>
      endif
      COM_INTERFACE_BEG IDirect3DVertexBuffer9, IDirect3DResource9, <B64BB1B5-FD70-4DF6-BF91-19D0A12455E3>
        COM_MTD_STD Lock_, UINT, UINT, ptr ptr, DWORD
        COM_MTD_STD Unlock
        COM_MTD_STD GetDesc, ptr D3DVERTEXBUFFER_DESC
      COM_INTERFACE_END

      LPDIRECT3DVERTEXBUFFER9 typedef ptr IDirect3DVertexBuffer9
      PDIRECT3DVERTEXBUFFER9 typedef ptr IDirect3DVertexBuffer9
      IDirect3DVertexBuffer9_QueryInterface macro p, a, b
        .err <IDirect3DVertexBuffer9_QueryInterface: C code, not translated>
        exitm <0>
      endm
      IDirect3DVertexBuffer9_AddRef macro p
        .err <IDirect3DVertexBuffer9_AddRef: C code, not translated>
        exitm <0>
      endm
      IDirect3DVertexBuffer9_Release macro p
        .err <IDirect3DVertexBuffer9_Release: C code, not translated>
        exitm <0>
      endm
      IDirect3DVertexBuffer9_GetDevice macro p, a
        .err <IDirect3DVertexBuffer9_GetDevice: C code, not translated>
        exitm <0>
      endm
      IDirect3DVertexBuffer9_SetPrivateData macro p, a, b, c_, d
        .err <IDirect3DVertexBuffer9_SetPrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DVertexBuffer9_GetPrivateData macro p, a, b, c_
        .err <IDirect3DVertexBuffer9_GetPrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DVertexBuffer9_FreePrivateData macro p, a
        .err <IDirect3DVertexBuffer9_FreePrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DVertexBuffer9_SetPriority macro p, a
        .err <IDirect3DVertexBuffer9_SetPriority: C code, not translated>
        exitm <0>
      endm
      IDirect3DVertexBuffer9_GetPriority macro p
        .err <IDirect3DVertexBuffer9_GetPriority: C code, not translated>
        exitm <0>
      endm
      IDirect3DVertexBuffer9_PreLoad macro p
        .err <IDirect3DVertexBuffer9_PreLoad: C code, not translated>
        exitm <0>
      endm
      IDirect3DVertexBuffer9_GetType macro p
        .err <IDirect3DVertexBuffer9_GetType: C code, not translated>
        exitm <0>
      endm
      IDirect3DVertexBuffer9_Lock macro p, a, b, c_, d
        .err <IDirect3DVertexBuffer9_Lock: C code, not translated>
        exitm <0>
      endm
      IDirect3DVertexBuffer9_Unlock macro p
        .err <IDirect3DVertexBuffer9_Unlock: C code, not translated>
        exitm <0>
      endm
      IDirect3DVertexBuffer9_GetDesc macro p, a
        .err <IDirect3DVertexBuffer9_GetDesc: C code, not translated>
        exitm <0>
      endm
      ifndef INTERFACE
      INTERFACE equ <IDirect3DIndexBuffer9>
      endif
      COM_INTERFACE_BEG IDirect3DIndexBuffer9, IDirect3DResource9, <7C9DD65E-D3F7-4529-ACEE-785830ACDE35>
        COM_MTD_STD Lock_, UINT, UINT, ptr ptr, DWORD
        COM_MTD_STD Unlock
        COM_MTD_STD GetDesc, ptr D3DINDEXBUFFER_DESC
      COM_INTERFACE_END

      LPDIRECT3DINDEXBUFFER9 typedef ptr IDirect3DIndexBuffer9
      PDIRECT3DINDEXBUFFER9 typedef ptr IDirect3DIndexBuffer9
      IDirect3DIndexBuffer9_QueryInterface macro p, a, b
        .err <IDirect3DIndexBuffer9_QueryInterface: C code, not translated>
        exitm <0>
      endm
      IDirect3DIndexBuffer9_AddRef macro p
        .err <IDirect3DIndexBuffer9_AddRef: C code, not translated>
        exitm <0>
      endm
      IDirect3DIndexBuffer9_Release macro p
        .err <IDirect3DIndexBuffer9_Release: C code, not translated>
        exitm <0>
      endm
      IDirect3DIndexBuffer9_GetDevice macro p, a
        .err <IDirect3DIndexBuffer9_GetDevice: C code, not translated>
        exitm <0>
      endm
      IDirect3DIndexBuffer9_SetPrivateData macro p, a, b, c_, d
        .err <IDirect3DIndexBuffer9_SetPrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DIndexBuffer9_GetPrivateData macro p, a, b, c_
        .err <IDirect3DIndexBuffer9_GetPrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DIndexBuffer9_FreePrivateData macro p, a
        .err <IDirect3DIndexBuffer9_FreePrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DIndexBuffer9_SetPriority macro p, a
        .err <IDirect3DIndexBuffer9_SetPriority: C code, not translated>
        exitm <0>
      endm
      IDirect3DIndexBuffer9_GetPriority macro p
        .err <IDirect3DIndexBuffer9_GetPriority: C code, not translated>
        exitm <0>
      endm
      IDirect3DIndexBuffer9_PreLoad macro p
        .err <IDirect3DIndexBuffer9_PreLoad: C code, not translated>
        exitm <0>
      endm
      IDirect3DIndexBuffer9_GetType macro p
        .err <IDirect3DIndexBuffer9_GetType: C code, not translated>
        exitm <0>
      endm
      IDirect3DIndexBuffer9_Lock macro p, a, b, c_, d
        .err <IDirect3DIndexBuffer9_Lock: C code, not translated>
        exitm <0>
      endm
      IDirect3DIndexBuffer9_Unlock macro p
        .err <IDirect3DIndexBuffer9_Unlock: C code, not translated>
        exitm <0>
      endm
      IDirect3DIndexBuffer9_GetDesc macro p, a
        .err <IDirect3DIndexBuffer9_GetDesc: C code, not translated>
        exitm <0>
      endm
      ifndef INTERFACE
      INTERFACE equ <IDirect3DSurface9>
      endif
      COM_INTERFACE_BEG IDirect3DSurface9, IDirect3DResource9, <0CFBAF3A-9FF6-429A-99B3-A2796AF8B89B>
        COM_MTD_STD GetContainer, REFIID, ptr ptr
        COM_MTD_STD GetDesc, ptr D3DSURFACE_DESC
        COM_MTD_STD LockRect, ptr D3DLOCKED_RECT, ptr RECT, DWORD
        COM_MTD_STD UnlockRect
        COM_MTD_STD GetDC, ptr HDC
        COM_MTD_STD ReleaseDC, HDC
      COM_INTERFACE_END

      LPDIRECT3DSURFACE9 typedef ptr IDirect3DSurface9
      PDIRECT3DSURFACE9 typedef ptr IDirect3DSurface9
      IDirect3DSurface9_QueryInterface macro p, a, b
        .err <IDirect3DSurface9_QueryInterface: C code, not translated>
        exitm <0>
      endm
      IDirect3DSurface9_AddRef macro p
        .err <IDirect3DSurface9_AddRef: C code, not translated>
        exitm <0>
      endm
      IDirect3DSurface9_Release macro p
        .err <IDirect3DSurface9_Release: C code, not translated>
        exitm <0>
      endm
      IDirect3DSurface9_GetDevice macro p, a
        .err <IDirect3DSurface9_GetDevice: C code, not translated>
        exitm <0>
      endm
      IDirect3DSurface9_SetPrivateData macro p, a, b, c_, d
        .err <IDirect3DSurface9_SetPrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DSurface9_GetPrivateData macro p, a, b, c_
        .err <IDirect3DSurface9_GetPrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DSurface9_FreePrivateData macro p, a
        .err <IDirect3DSurface9_FreePrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DSurface9_SetPriority macro p, a
        .err <IDirect3DSurface9_SetPriority: C code, not translated>
        exitm <0>
      endm
      IDirect3DSurface9_GetPriority macro p
        .err <IDirect3DSurface9_GetPriority: C code, not translated>
        exitm <0>
      endm
      IDirect3DSurface9_PreLoad macro p
        .err <IDirect3DSurface9_PreLoad: C code, not translated>
        exitm <0>
      endm
      IDirect3DSurface9_GetType macro p
        .err <IDirect3DSurface9_GetType: C code, not translated>
        exitm <0>
      endm
      IDirect3DSurface9_GetContainer macro p, a, b
        .err <IDirect3DSurface9_GetContainer: C code, not translated>
        exitm <0>
      endm
      IDirect3DSurface9_GetDesc macro p, a
        .err <IDirect3DSurface9_GetDesc: C code, not translated>
        exitm <0>
      endm
      IDirect3DSurface9_LockRect macro p, a, b, c_
        .err <IDirect3DSurface9_LockRect: C code, not translated>
        exitm <0>
      endm
      IDirect3DSurface9_UnlockRect macro p
        .err <IDirect3DSurface9_UnlockRect: C code, not translated>
        exitm <0>
      endm
      IDirect3DSurface9_GetDC macro p, a
        .err <IDirect3DSurface9_GetDC: C code, not translated>
        exitm <0>
      endm
      IDirect3DSurface9_ReleaseDC macro p, a
        .err <IDirect3DSurface9_ReleaseDC: C code, not translated>
        exitm <0>
      endm
      ifndef INTERFACE
      INTERFACE equ <IDirect3DVolume9>
      endif
      COM_INTERFACE_BEG IDirect3DVolume9, IUnknown, <24F416E6-1F67-4AA7-B88E-D33F6F3128A1>
        COM_MTD_STD GetDevice, ptr ptr IDirect3DDevice9
        COM_MTD_STD SetPrivateData, REFGUID, ptr, DWORD, DWORD
        COM_MTD_STD GetPrivateData, REFGUID, ptr, ptr DWORD
        COM_MTD_STD FreePrivateData, REFGUID
        COM_MTD_STD GetContainer, REFIID, ptr ptr
        COM_MTD_STD GetDesc, ptr D3DVOLUME_DESC
        COM_MTD_STD LockBox, ptr D3DLOCKED_BOX, ptr D3DBOX, DWORD
        COM_MTD_STD UnlockBox
      COM_INTERFACE_END

      LPDIRECT3DVOLUME9 typedef ptr IDirect3DVolume9
      PDIRECT3DVOLUME9 typedef ptr IDirect3DVolume9
      IDirect3DVolume9_QueryInterface macro p, a, b
        .err <IDirect3DVolume9_QueryInterface: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolume9_AddRef macro p
        .err <IDirect3DVolume9_AddRef: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolume9_Release macro p
        .err <IDirect3DVolume9_Release: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolume9_GetDevice macro p, a
        .err <IDirect3DVolume9_GetDevice: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolume9_SetPrivateData macro p, a, b, c_, d
        .err <IDirect3DVolume9_SetPrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolume9_GetPrivateData macro p, a, b, c_
        .err <IDirect3DVolume9_GetPrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolume9_FreePrivateData macro p, a
        .err <IDirect3DVolume9_FreePrivateData: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolume9_GetContainer macro p, a, b
        .err <IDirect3DVolume9_GetContainer: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolume9_GetDesc macro p, a
        .err <IDirect3DVolume9_GetDesc: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolume9_LockBox macro p, a, b, c_
        .err <IDirect3DVolume9_LockBox: C code, not translated>
        exitm <0>
      endm
      IDirect3DVolume9_UnlockBox macro p
        .err <IDirect3DVolume9_UnlockBox: C code, not translated>
        exitm <0>
      endm
      ifndef INTERFACE
      INTERFACE equ <IDirect3DQuery9>
      endif
      COM_INTERFACE_BEG IDirect3DQuery9, IUnknown, <D9771460-A695-4F26-BBD3-27B840B541CC>
        COM_MTD_STD GetDevice, ptr ptr IDirect3DDevice9
        COM_MTD_STD GetType
        COM_MTD_STD GetDataSize
        COM_MTD_STD Issue, DWORD
        COM_MTD_STD GetData, ptr, DWORD, DWORD
      COM_INTERFACE_END

      LPDIRECT3DQUERY9 typedef ptr IDirect3DQuery9
      PDIRECT3DQUERY9 typedef ptr IDirect3DQuery9
      IDirect3DQuery9_QueryInterface macro p, a, b
        .err <IDirect3DQuery9_QueryInterface: C code, not translated>
        exitm <0>
      endm
      IDirect3DQuery9_AddRef macro p
        .err <IDirect3DQuery9_AddRef: C code, not translated>
        exitm <0>
      endm
      IDirect3DQuery9_Release macro p
        .err <IDirect3DQuery9_Release: C code, not translated>
        exitm <0>
      endm
      IDirect3DQuery9_GetDevice macro p, a
        .err <IDirect3DQuery9_GetDevice: C code, not translated>
        exitm <0>
      endm
      IDirect3DQuery9_GetType macro p
        .err <IDirect3DQuery9_GetType: C code, not translated>
        exitm <0>
      endm
      IDirect3DQuery9_GetDataSize macro p
        .err <IDirect3DQuery9_GetDataSize: C code, not translated>
        exitm <0>
      endm
      IDirect3DQuery9_Issue macro p, a
        .err <IDirect3DQuery9_Issue: C code, not translated>
        exitm <0>
      endm
      IDirect3DQuery9_GetData macro p, a, b, c_
        .err <IDirect3DQuery9_GetData: C code, not translated>
        exitm <0>
      endm
      ifndef D3DSPD_IUNKNOWN
      D3DSPD_IUNKNOWN equ 00000001h
      endif
      ifndef D3DCREATE_FPU_PRESERVE
      D3DCREATE_FPU_PRESERVE equ 00000002h
      endif
      ifndef D3DCREATE_MULTITHREADED
      D3DCREATE_MULTITHREADED equ 00000004h
      endif
      ifndef D3DCREATE_PUREDEVICE
      D3DCREATE_PUREDEVICE equ 00000010h
      endif
      ifndef D3DCREATE_SOFTWARE_VERTEXPROCESSING
      D3DCREATE_SOFTWARE_VERTEXPROCESSING equ 00000020h
      endif
      ifndef D3DCREATE_HARDWARE_VERTEXPROCESSING
      D3DCREATE_HARDWARE_VERTEXPROCESSING equ 00000040h
      endif
      ifndef D3DCREATE_MIXED_VERTEXPROCESSING
      D3DCREATE_MIXED_VERTEXPROCESSING equ 00000080h
      endif
      ifndef D3DCREATE_DISABLE_DRIVER_MANAGEMENT
      D3DCREATE_DISABLE_DRIVER_MANAGEMENT equ 00000100h
      endif
      ifndef D3DCREATE_ADAPTERGROUP_DEVICE
      D3DCREATE_ADAPTERGROUP_DEVICE equ 00000200h
      endif
      ifndef D3DADAPTER_DEFAULT
      D3DADAPTER_DEFAULT equ 0
      endif
      ifndef D3DENUM_NO_DRIVERVERSION
      D3DENUM_NO_DRIVERVERSION equ 00000004h
      endif
      ifndef D3DPRESENT_BACK_BUFFERS_MAX
      D3DPRESENT_BACK_BUFFERS_MAX equ 3
      endif
      ifndef D3DSGR_NO_CALIBRATION
      D3DSGR_NO_CALIBRATION equ 00000000h
      endif
      ifndef D3DSGR_CALIBRATE
      D3DSGR_CALIBRATE equ 00000001h
      endif
      ifndef D3DCURSOR_IMMEDIATE_UPDATE
      D3DCURSOR_IMMEDIATE_UPDATE equ 00000001h
      endif
      ifndef D3DPRESENT_DONOTWAIT
      D3DPRESENT_DONOTWAIT equ 00000001h
      endif
      ifndef D3DPRESENT_LINEAR_CONTENT
      D3DPRESENT_LINEAR_CONTENT equ 00000002h
      endif
      ifndef _FACD3D
      _FACD3D equ 876h
      endif
      MAKE_D3DHRESULT macro code
        exitm <MAKE_HRESULT(1, _FACD3D, code)>
      endm
      MAKE_D3DSTATUS macro code
        exitm <MAKE_HRESULT(0, _FACD3D, code)>
      endm
      ifndef D3D_OK
      D3D_OK equ <S_OK>
      endif
      ifndef D3DERR_WRONGTEXTUREFORMAT
      D3DERR_WRONGTEXTUREFORMAT equ MAKE_D3DHRESULT(2072)
      endif
      ifndef D3DERR_UNSUPPORTEDCOLOROPERATION
      D3DERR_UNSUPPORTEDCOLOROPERATION equ MAKE_D3DHRESULT(2073)
      endif
      ifndef D3DERR_UNSUPPORTEDCOLORARG
      D3DERR_UNSUPPORTEDCOLORARG equ MAKE_D3DHRESULT(2074)
      endif
      ifndef D3DERR_UNSUPPORTEDALPHAOPERATION
      D3DERR_UNSUPPORTEDALPHAOPERATION equ MAKE_D3DHRESULT(2075)
      endif
      ifndef D3DERR_UNSUPPORTEDALPHAARG
      D3DERR_UNSUPPORTEDALPHAARG equ MAKE_D3DHRESULT(2076)
      endif
      ifndef D3DERR_TOOMANYOPERATIONS
      D3DERR_TOOMANYOPERATIONS equ MAKE_D3DHRESULT(2077)
      endif
      ifndef D3DERR_CONFLICTINGTEXTUREFILTER
      D3DERR_CONFLICTINGTEXTUREFILTER equ MAKE_D3DHRESULT(2078)
      endif
      ifndef D3DERR_UNSUPPORTEDFACTORVALUE
      D3DERR_UNSUPPORTEDFACTORVALUE equ MAKE_D3DHRESULT(2079)
      endif
      ifndef D3DERR_CONFLICTINGRENDERSTATE
      D3DERR_CONFLICTINGRENDERSTATE equ MAKE_D3DHRESULT(2081)
      endif
      ifndef D3DERR_UNSUPPORTEDTEXTUREFILTER
      D3DERR_UNSUPPORTEDTEXTUREFILTER equ MAKE_D3DHRESULT(2082)
      endif
      ifndef D3DERR_CONFLICTINGTEXTUREPALETTE
      D3DERR_CONFLICTINGTEXTUREPALETTE equ MAKE_D3DHRESULT(2086)
      endif
      ifndef D3DERR_DRIVERINTERNALERROR
      D3DERR_DRIVERINTERNALERROR equ MAKE_D3DHRESULT(2087)
      endif
      ifndef D3DERR_NOTFOUND
      D3DERR_NOTFOUND equ MAKE_D3DHRESULT(2150)
      endif
      ifndef D3DERR_MOREDATA
      D3DERR_MOREDATA equ MAKE_D3DHRESULT(2151)
      endif
      ifndef D3DERR_DEVICELOST
      D3DERR_DEVICELOST equ MAKE_D3DHRESULT(2152)
      endif
      ifndef D3DERR_DEVICENOTRESET
      D3DERR_DEVICENOTRESET equ MAKE_D3DHRESULT(2153)
      endif
      ifndef D3DERR_NOTAVAILABLE
      D3DERR_NOTAVAILABLE equ MAKE_D3DHRESULT(2154)
      endif
      ifndef D3DERR_OUTOFVIDEOMEMORY
      D3DERR_OUTOFVIDEOMEMORY equ MAKE_D3DHRESULT(380)
      endif
      ifndef D3DERR_INVALIDDEVICE
      D3DERR_INVALIDDEVICE equ MAKE_D3DHRESULT(2155)
      endif
      ifndef D3DERR_INVALIDCALL
      D3DERR_INVALIDCALL equ MAKE_D3DHRESULT(2156)
      endif
      ifndef D3DERR_DRIVERINVALIDCALL
      D3DERR_DRIVERINVALIDCALL equ MAKE_D3DHRESULT(2157)
      endif
      ifndef D3DERR_WASSTILLDRAWING
      D3DERR_WASSTILLDRAWING equ MAKE_D3DHRESULT(540)
      endif
      ifndef D3DOK_NOAUTOGEN
      D3DOK_NOAUTOGEN equ MAKE_D3DSTATUS(2159)
      endif
    endif
  endif
endif
