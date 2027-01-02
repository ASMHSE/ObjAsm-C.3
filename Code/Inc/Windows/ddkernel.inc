;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 16:42:51
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\ddkernel.h
;             Created on (UTC) 11/09/2021 17:29:48
;             Last modified on (UTC) 11/09/2021 17:29:48

ifndef __DDKM_INCLUDED__
  __DDKM_INCLUDED__ equ <>
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    ifndef COM_NO_WINDOWS_H
    COM_NO_WINDOWS_H equ <>
    endif
    include objbase.inc
    ;[...]
    DEFINE_GUID IID_IDirectDrawKernel, 8D56C120h, 6A08h, 11D0h, 9Bh, 06h, 00h, 0A0h, 0C9h, 03h, 0A3h, 0B8h
    DEFINE_GUID IID_IDirectDrawSurfaceKernel, 60755DA0h, 6A40h, 11D0h, 9Bh, 06h, 00h, 0A0h, 0C9h, 03h, 0A3h, 0B8h
    LPDIRECTDRAWKERNEL typedef ptr IDirectDrawKernel
    LPDIRECTDRAWSURFACEKERNEL typedef ptr IDirectDrawSurfaceKernel
    LPDDKERNELCAPS typedef ptr DDKERNELCAPS
    ifndef INTERFACE
    INTERFACE equ <IDirectDrawKernel>
    endif
    COM_INTERFACE_BEG IDirectDrawKernel, IUnknown, <8D56C120-6A08-11D0-9B06-00A0C903A3B8>
      COM_MTD_STD GetCaps, LPDDKERNELCAPS
      COM_MTD_STD GetKernelHandle, PULONG_PTR
      COM_MTD_STD ReleaseKernelHandle
    COM_INTERFACE_END

    IDirectDrawKernel_GetCaps macro p, a
      .err <IDirectDrawKernel_GetCaps: C code, not translated>
      exitm <0>
    endm
    IDirectDrawKernel_GetKernelHandle macro p, a
      .err <IDirectDrawKernel_GetKernelHandle: C code, not translated>
      exitm <0>
    endm
    IDirectDrawKernel_ReleaseKernelHandle macro p
      .err <IDirectDrawKernel_ReleaseKernelHandle: C code, not translated>
      exitm <0>
    endm
    ifndef INTERFACE
    INTERFACE equ <IDirectDrawSurfaceKernel>
    endif
    COM_INTERFACE_BEG IDirectDrawSurfaceKernel, IUnknown, <60755DA0-6A40-11D0-9B06-00A0C903A3B8>
      COM_MTD_STD GetKernelHandle, PULONG_PTR
      COM_MTD_STD ReleaseKernelHandle
    COM_INTERFACE_END

    IDirectDrawSurfaceKernel_GetKernelHandle macro p, a
      .err <IDirectDrawSurfaceKernel_GetKernelHandle: C code, not translated>
      exitm <0>
    endm
    IDirectDrawSurfaceKernel_ReleaseKernelHandle macro p
      .err <IDirectDrawSurfaceKernel_ReleaseKernelHandle: C code, not translated>
      exitm <0>
    endm
    DDKERNELCAPS struct
      dwSize DWORD ?
      dwCaps DWORD ?
      dwIRQCaps DWORD ?
    DDKERNELCAPS ends
    _DDKERNELCAPS typedef DDKERNELCAPS
    LPDDKERNELCAPS typedef ptr DDKERNELCAPS
    DDKERNELCAPS_SKIPFIELDS equ 00000001h
    DDKERNELCAPS_AUTOFLIP equ 00000002h
    DDKERNELCAPS_SETSTATE equ 00000004h
    DDKERNELCAPS_LOCK equ 00000008h
    DDKERNELCAPS_FLIPVIDEOPORT equ 00000010h
    DDKERNELCAPS_FLIPOVERLAY equ 00000020h
    DDKERNELCAPS_CAPTURE_SYSMEM equ 00000040h
    DDKERNELCAPS_CAPTURE_NONLOCALVIDMEM equ 00000080h
    DDKERNELCAPS_FIELDPOLARITY equ 00000100h
    DDKERNELCAPS_CAPTURE_INVERTED equ 00000200h
    DDIRQ_DISPLAY_VSYNC equ 00000001h
    DDIRQ_RESERVED1 equ 00000002h
    DDIRQ_VPORT0_VSYNC equ 00000004h
    DDIRQ_VPORT0_LINE equ 00000008h
    DDIRQ_VPORT1_VSYNC equ 00000010h
    DDIRQ_VPORT1_LINE equ 00000020h
    DDIRQ_VPORT2_VSYNC equ 00000040h
    DDIRQ_VPORT2_LINE equ 00000080h
    DDIRQ_VPORT3_VSYNC equ 00000100h
    DDIRQ_VPORT3_LINE equ 00000200h
    DDIRQ_VPORT4_VSYNC equ 00000400h
    DDIRQ_VPORT4_LINE equ 00000800h
    DDIRQ_VPORT5_VSYNC equ 00001000h
    DDIRQ_VPORT5_LINE equ 00002000h
    DDIRQ_VPORT6_VSYNC equ 00004000h
    DDIRQ_VPORT6_LINE equ 00008000h
    DDIRQ_VPORT7_VSYNC equ 00010000h
    DDIRQ_VPORT7_LINE equ 00020000h
    DDIRQ_VPORT8_VSYNC equ 00040000h
    DDIRQ_VPORT8_LINE equ 00080000h
    DDIRQ_VPORT9_VSYNC equ 00010000h
    DDIRQ_VPORT9_LINE equ 00020000h
  endif
endif
