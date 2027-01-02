;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 16:42:51
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\dvp.h
;             Created on (UTC) 11/09/2021 17:29:48
;             Last modified on (UTC) 11/09/2021 17:29:48

ifndef __DVP_INCLUDED__
  __DVP_INCLUDED__ equ <>
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    DEFINE_GUID IID_IDDVideoPortContainer, 6C142760h, 0A733h, 11CEh, 0A5h, 21h, 00h, 20h, 0AFh, 0Bh, 0E5h, 60h
    DEFINE_GUID IID_IDirectDrawVideoPort, 0B36D93E0h, 2B43h, 11CFh, 0A2h, 0DEh, 00h, 0AAh, 00h, 0B9h, 33h, 56h
    DEFINE_GUID IID_IDirectDrawVideoPortNotify, 0A655FB94h, 0589h, 4E57h, 0B3h, 33h, 56h, 7Ah, 89h, 46h, 8Ch, 88h
    DEFINE_GUID DDVPTYPE_E_HREFH_VREFH, 54F39980h, 0DA60h, 11CFh, 9Bh, 06h, 00h, 0A0h, 0C9h, 03h, 0A3h, 0B8h
    DEFINE_GUID DDVPTYPE_E_HREFH_VREFL, 92783220h, 0DA60h, 11CFh, 9Bh, 06h, 00h, 0A0h, 0C9h, 03h, 0A3h, 0B8h
    DEFINE_GUID DDVPTYPE_E_HREFL_VREFH, 0A07A02E0h, 0DA60h, 11CFh, 9Bh, 06h, 00h, 0A0h, 0C9h, 03h, 0A3h, 0B8h
    DEFINE_GUID DDVPTYPE_E_HREFL_VREFL, 0E09C77E0h, 0DA60h, 11CFh, 9Bh, 06h, 00h, 0A0h, 0C9h, 03h, 0A3h, 0B8h
    DEFINE_GUID DDVPTYPE_CCIR656, 0FCA326A0h, 0DA60h, 11CFh, 9Bh, 06h, 00h, 0A0h, 0C9h, 03h, 0A3h, 0B8h
    DEFINE_GUID DDVPTYPE_BROOKTREE, 1352A560h, 0DA61h, 11CFh, 9Bh, 06h, 00h, 0A0h, 0C9h, 03h, 0A3h, 0B8h
    DEFINE_GUID DDVPTYPE_PHILIPS, 332CF160h, 0DA61h, 11CFh, 9Bh, 06h, 00h, 0A0h, 0C9h, 03h, 0A3h, 0B8h
    ifndef GUID_DEFS_ONLY
      ifndef COM_NO_WINDOWS_H
      COM_NO_WINDOWS_H equ <>
      endif
      include objbase.inc
      ;[...]
      ifndef MAXULONG_PTR
        ifndef ULONG_PTR
        ULONG_PTR equ <DWORD>
        endif
      endif
      ;[...]
      LPDDVIDEOPORTCONTAINER typedef ptr IDDVideoPortContainer
      LPDIRECTDRAWVIDEOPORT typedef ptr IDirectDrawVideoPort
      LPDIRECTDRAWVIDEOPORTNOTIFY typedef ptr IDirectDrawVideoPortNotify
      LPDDVIDEOPORTCONNECT typedef ptr DDVIDEOPORTCONNECT
      LPDDVIDEOPORTCAPS typedef ptr DDVIDEOPORTCAPS
      LPDDVIDEOPORTDESC typedef ptr DDVIDEOPORTDESC
      LPDDVIDEOPORTINFO typedef ptr DDVIDEOPORTINFO
      LPDDVIDEOPORTBANDWIDTH typedef ptr DDVIDEOPORTBANDWIDTH
      LPDDVIDEOPORTSTATUS typedef ptr DDVIDEOPORTSTATUS
      LPDDVIDEOPORTNOTIFY typedef ptr DDVIDEOPORTNOTIFY
      ;DDVIDEOPORTCONTAINERCALLBACKS typedef IDDVideoPortContainerVtbl (written after IDDVideoPortContainerVtbl)
      ;DIRECTDRAWVIDEOPORTCALLBACKS typedef IDirectDrawVideoPortVtbl (written after IDirectDrawVideoPortVtbl)
      ;DIRECTDRAWVIDEOPORTNOTIFYCALLBACKS typedef IDirectDrawVideoPortNotifyVtbl (written after IDirectDrawVideoPortNotifyVtbl)
      TYPE_LPDDENUMVIDEOCALLBACK typedef proto WIN_STD_CALL_CONV :LPDDVIDEOPORTCAPS, :LPVOID
      LPDDENUMVIDEOCALLBACK typedef ptr TYPE_LPDDENUMVIDEOCALLBACK

      ifndef INTERFACE
      INTERFACE equ <IDDVideoPortContainer>
      endif
      COM_INTERFACE_BEG IDDVideoPortContainer, IUnknown, <6C142760-A733-11CE-A521-0020AF0BE560>
        COM_MTD_STD CreateVideoPort, DWORD, LPDDVIDEOPORTDESC, ptr LPDIRECTDRAWVIDEOPORT, ptr IUnknown
        COM_MTD_STD EnumVideoPorts, DWORD, LPDDVIDEOPORTCAPS, LPVOID, LPDDENUMVIDEOCALLBACK
        COM_MTD_STD GetVideoPortConnectInfo, DWORD, LPDWORD, LPDDVIDEOPORTCONNECT
        COM_MTD_STD QueryVideoPortStatus, DWORD, LPDDVIDEOPORTSTATUS
      COM_INTERFACE_END

      IVideoPortContainer_QueryInterface macro p, a, b
        .err <IVideoPortContainer_QueryInterface: C code, not translated>
        exitm <0>
      endm
      IVideoPortContainer_AddRef macro p
        .err <IVideoPortContainer_AddRef: C code, not translated>
        exitm <0>
      endm
      IVideoPortContainer_Release macro p
        .err <IVideoPortContainer_Release: C code, not translated>
        exitm <0>
      endm
      IVideoPortContainer_CreateVideoPort macro p, a, b, c_, d
        .err <IVideoPortContainer_CreateVideoPort: C code, not translated>
        exitm <0>
      endm
      IVideoPortContainer_EnumVideoPorts macro p, a, b, c_, d
        .err <IVideoPortContainer_EnumVideoPorts: C code, not translated>
        exitm <0>
      endm
      IVideoPortContainer_GetVideoPortConnectInfo macro p, a, b, c_
        .err <IVideoPortContainer_GetVideoPortConnectInfo: C code, not translated>
        exitm <0>
      endm
      IVideoPortContainer_QueryVideoPortStatus macro p, a, b
        .err <IVideoPortContainer_QueryVideoPortStatus: C code, not translated>
        exitm <0>
      endm
      ifndef INTERFACE
      INTERFACE equ <IDirectDrawVideoPort>
      endif
      COM_INTERFACE_BEG IDirectDrawVideoPort, IUnknown, <B36D93E0-2B43-11CF-A2DE-00AA00B93356>
        COM_MTD_STD Flip, LPDIRECTDRAWSURFACE, DWORD
        COM_MTD_STD GetBandwidthInfo, LPDDPIXELFORMAT, DWORD, DWORD, DWORD, LPDDVIDEOPORTBANDWIDTH
        COM_MTD_STD GetColorControls, LPDDCOLORCONTROL
        COM_MTD_STD GetInputFormats, LPDWORD, LPDDPIXELFORMAT, DWORD
        COM_MTD_STD GetOutputFormats, LPDDPIXELFORMAT, LPDWORD, LPDDPIXELFORMAT, DWORD
        COM_MTD_STD GetFieldPolarity, LPBOOL
        COM_MTD_STD GetVideoLine, LPDWORD
        COM_MTD_STD GetVideoSignalStatus, LPDWORD
        COM_MTD_STD SetColorControls, LPDDCOLORCONTROL
        COM_MTD_STD SetTargetSurface, LPDIRECTDRAWSURFACE, DWORD
        COM_MTD_STD StartVideo, LPDDVIDEOPORTINFO
        COM_MTD_STD StopVideo
        COM_MTD_STD UpdateVideo, LPDDVIDEOPORTINFO
        COM_MTD_STD WaitForSync, DWORD, DWORD, DWORD
      COM_INTERFACE_END

      IVideoPort_QueryInterface macro p, a, b
        .err <IVideoPort_QueryInterface: C code, not translated>
        exitm <0>
      endm
      IVideoPort_AddRef macro p
        .err <IVideoPort_AddRef: C code, not translated>
        exitm <0>
      endm
      IVideoPort_Release macro p
        .err <IVideoPort_Release: C code, not translated>
        exitm <0>
      endm
      IVideoPort_SetTargetSurface macro p, a, b
        .err <IVideoPort_SetTargetSurface: C code, not translated>
        exitm <0>
      endm
      IVideoPort_Flip macro p, a, b
        .err <IVideoPort_Flip: C code, not translated>
        exitm <0>
      endm
      IVideoPort_GetBandwidthInfo macro p, a, b, c_, d, e
        .err <IVideoPort_GetBandwidthInfo: C code, not translated>
        exitm <0>
      endm
      IVideoPort_GetColorControls macro p, a
        .err <IVideoPort_GetColorControls: C code, not translated>
        exitm <0>
      endm
      IVideoPort_GetInputFormats macro p, a, b, c_
        .err <IVideoPort_GetInputFormats: C code, not translated>
        exitm <0>
      endm
      IVideoPort_GetOutputFormats macro p, a, b, c_, d
        .err <IVideoPort_GetOutputFormats: C code, not translated>
        exitm <0>
      endm
      IVideoPort_GetFieldPolarity macro p, a
        .err <IVideoPort_GetFieldPolarity: C code, not translated>
        exitm <0>
      endm
      IVideoPort_GetVideoLine macro p, a
        .err <IVideoPort_GetVideoLine: C code, not translated>
        exitm <0>
      endm
      IVideoPort_GetVideoSignalStatus macro p, a
        .err <IVideoPort_GetVideoSignalStatus: C code, not translated>
        exitm <0>
      endm
      IVideoPort_SetColorControls macro p, a
        .err <IVideoPort_SetColorControls: C code, not translated>
        exitm <0>
      endm
      IVideoPort_StartVideo macro p, a
        .err <IVideoPort_StartVideo: C code, not translated>
        exitm <0>
      endm
      IVideoPort_StopVideo macro p
        .err <IVideoPort_StopVideo: C code, not translated>
        exitm <0>
      endm
      IVideoPort_UpdateVideo macro p, a
        .err <IVideoPort_UpdateVideo: C code, not translated>
        exitm <0>
      endm
      IVideoPort_WaitForSync macro p, a, b, c_
        .err <IVideoPort_WaitForSync: C code, not translated>
        exitm <0>
      endm
      if (_WIN32_WINNT ge _WIN32_WINNT_WINXP)
        ifndef INTERFACE
        INTERFACE equ <IDirectDrawVideoPortNotify>
        endif
        COM_INTERFACE_BEG IDirectDrawVideoPortNotify, IUnknown, <A655FB94-0589-4E57-B333-567A89468C88>
          COM_MTD_STD AcquireNotification, ptr HANDLE, LPDDVIDEOPORTNOTIFY
          COM_MTD_STD ReleaseNotification, HANDLE
        COM_INTERFACE_END

        IVideoPortNotify_QueryInterface macro p, a, b
          .err <IVideoPortNotify_QueryInterface: C code, not translated>
          exitm <0>
        endm
        IVideoPortNotify_AddRef macro p
          .err <IVideoPortNotify_AddRef: C code, not translated>
          exitm <0>
        endm
        IVideoPortNotify_Release macro p
          .err <IVideoPortNotify_Release: C code, not translated>
          exitm <0>
        endm
        IVideoPortNotify_AcquireNotification macro p, a, b
          .err <IVideoPortNotify_AcquireNotification: C code, not translated>
          exitm <0>
        endm
        IVideoPortNotify_ReleaseNotification macro p, a
          .err <IVideoPortNotify_ReleaseNotification: C code, not translated>
          exitm <0>
        endm
        ;[...]
      endif
      DDVIDEOPORTCONNECT struct
        dwSize DWORD ?
        dwPortWidth DWORD ?
        guidTypeID GUID <>
        dwFlags DWORD ?
        dwReserved1 ULONG_PTR ?
      DDVIDEOPORTCONNECT ends
      _DDVIDEOPORTCONNECT typedef DDVIDEOPORTCONNECT
      DDVIDEOPORTCAPS struct
        dwSize DWORD ?
        dwFlags DWORD ?
        dwMaxWidth DWORD ?
        dwMaxVBIWidth DWORD ?
        dwMaxHeight DWORD ?
        dwVideoPortID DWORD ?
        dwCaps DWORD ?
        dwFX DWORD ?
        dwNumAutoFlipSurfaces DWORD ?
        dwAlignVideoPortBoundary DWORD ?
        dwAlignVideoPortPrescaleWidth DWORD ?
        dwAlignVideoPortCropBoundary DWORD ?
        dwAlignVideoPortCropWidth DWORD ?
        dwPreshrinkXStep DWORD ?
        dwPreshrinkYStep DWORD ?
        dwNumVBIAutoFlipSurfaces DWORD ?
        dwNumPreferredAutoflip DWORD ?
        wNumFilterTapsX WORD ?
        wNumFilterTapsY WORD ?
      DDVIDEOPORTCAPS ends
      _DDVIDEOPORTCAPS typedef DDVIDEOPORTCAPS
      DDVPD_WIDTH equ 00000001h
      DDVPD_HEIGHT equ 00000002h
      DDVPD_ID equ 00000004h
      DDVPD_CAPS equ 00000008h
      DDVPD_FX equ 00000010h
      DDVPD_AUTOFLIP equ 00000020h
      DDVPD_ALIGN equ 00000040h
      DDVPD_PREFERREDAUTOFLIP equ 00000080h
      DDVPD_FILTERQUALITY equ 00000100h
      DDVIDEOPORTDESC struct
        dwSize DWORD ?
        dwFieldWidth DWORD ?
        dwVBIWidth DWORD ?
        dwFieldHeight DWORD ?
        dwMicrosecondsPerField DWORD ?
        dwMaxPixelsPerSecond DWORD ?
        dwVideoPortID DWORD ?
        dwReserved1 DWORD ?
        VideoPortType DDVIDEOPORTCONNECT <>
        dwReserved2 ULONG_PTR ?
        dwReserved3 ULONG_PTR ?
      DDVIDEOPORTDESC ends
      _DDVIDEOPORTDESC typedef DDVIDEOPORTDESC
      DDVIDEOPORTINFO struct
        dwSize DWORD ?
        dwOriginX DWORD ?
        dwOriginY DWORD ?
        dwVPFlags DWORD ?
        rCrop RECT <>
        dwPrescaleWidth DWORD ?
        dwPrescaleHeight DWORD ?
        lpddpfInputFormat LPDDPIXELFORMAT ?
        lpddpfVBIInputFormat LPDDPIXELFORMAT ?
        lpddpfVBIOutputFormat LPDDPIXELFORMAT ?
        dwVBIHeight DWORD ?
        dwReserved1 ULONG_PTR ?
        dwReserved2 ULONG_PTR ?
      DDVIDEOPORTINFO ends
      _DDVIDEOPORTINFO typedef DDVIDEOPORTINFO
      DDVIDEOPORTBANDWIDTH struct
        dwSize DWORD ?
        dwCaps DWORD ?
        dwOverlay DWORD ?
        dwColorkey DWORD ?
        dwYInterpolate DWORD ?
        dwYInterpAndColorkey DWORD ?
        dwReserved1 ULONG_PTR ?
        dwReserved2 ULONG_PTR ?
      DDVIDEOPORTBANDWIDTH ends
      _DDVIDEOPORTBANDWIDTH typedef DDVIDEOPORTBANDWIDTH
      DDVIDEOPORTSTATUS struct
        dwSize DWORD ?
        bInUse BOOL ?
        dwFlags DWORD ?
        dwReserved1 DWORD ?
        VideoPortType DDVIDEOPORTCONNECT <>
        dwReserved2 ULONG_PTR ?
        dwReserved3 ULONG_PTR ?
      DDVIDEOPORTSTATUS ends
      _DDVIDEOPORTSTATUS typedef DDVIDEOPORTSTATUS
      DDVIDEOPORTNOTIFY struct
        ApproximateTimeStamp LARGE_INTEGER <>
        lField LONG ?
        dwSurfaceIndex UINT ?
        lDone LONG ?
      DDVIDEOPORTNOTIFY ends
      _DDVIDEOPORTNOTIFY typedef DDVIDEOPORTNOTIFY
      DDVPCONNECT_DOUBLECLOCK equ 00000001h
      DDVPCONNECT_VACT equ 00000002h
      DDVPCONNECT_INVERTPOLARITY equ 00000004h
      DDVPCONNECT_DISCARDSVREFDATA equ 00000008h
      DDVPCONNECT_HALFLINE equ 00000010h
      DDVPCONNECT_INTERLACED equ 00000020h
      DDVPCONNECT_SHAREEVEN equ 00000040h
      DDVPCONNECT_SHAREODD equ 00000080h
      DDVPCAPS_AUTOFLIP equ 00000001h
      DDVPCAPS_INTERLACED equ 00000002h
      DDVPCAPS_NONINTERLACED equ 00000004h
      DDVPCAPS_READBACKFIELD equ 00000008h
      DDVPCAPS_READBACKLINE equ 00000010h
      DDVPCAPS_SHAREABLE equ 00000020h
      DDVPCAPS_SKIPEVENFIELDS equ 00000040h
      DDVPCAPS_SKIPODDFIELDS equ 00000080h
      DDVPCAPS_SYNCMASTER equ 00000100h
      DDVPCAPS_VBISURFACE equ 00000200h
      DDVPCAPS_COLORCONTROL equ 00000400h
      DDVPCAPS_OVERSAMPLEDVBI equ 00000800h
      DDVPCAPS_SYSTEMMEMORY equ 00001000h
      DDVPCAPS_VBIANDVIDEOINDEPENDENT equ 00002000h
      DDVPCAPS_HARDWAREDEINTERLACE equ 00004000h
      DDVPFX_CROPTOPDATA equ 00000001h
      DDVPFX_CROPX equ 00000002h
      DDVPFX_CROPY equ 00000004h
      DDVPFX_INTERLEAVE equ 00000008h
      DDVPFX_MIRRORLEFTRIGHT equ 00000010h
      DDVPFX_MIRRORUPDOWN equ 00000020h
      DDVPFX_PRESHRINKX equ 00000040h
      DDVPFX_PRESHRINKY equ 00000080h
      DDVPFX_PRESHRINKXB equ 00000100h
      DDVPFX_PRESHRINKYB equ 00000200h
      DDVPFX_PRESHRINKXS equ 00000400h
      DDVPFX_PRESHRINKYS equ 00000800h
      DDVPFX_PRESTRETCHX equ 00001000h
      DDVPFX_PRESTRETCHY equ 00002000h
      DDVPFX_PRESTRETCHXN equ 00004000h
      DDVPFX_PRESTRETCHYN equ 00008000h
      DDVPFX_VBICONVERT equ 00010000h
      DDVPFX_VBINOSCALE equ 00020000h
      DDVPFX_IGNOREVBIXCROP equ 00040000h
      DDVPFX_VBINOINTERLEAVE equ 00080000h
      DDVP_AUTOFLIP equ 00000001h
      DDVP_CONVERT equ 00000002h
      DDVP_CROP equ 00000004h
      DDVP_INTERLEAVE equ 00000008h
      DDVP_MIRRORLEFTRIGHT equ 00000010h
      DDVP_MIRRORUPDOWN equ 00000020h
      DDVP_PRESCALE equ 00000040h
      DDVP_SKIPEVENFIELDS equ 00000080h
      DDVP_SKIPODDFIELDS equ 00000100h
      DDVP_SYNCMASTER equ 00000200h
      DDVP_VBICONVERT equ 00000400h
      DDVP_VBINOSCALE equ 00000800h
      DDVP_OVERRIDEBOBWEAVE equ 00001000h
      DDVP_IGNOREVBIXCROP equ 00002000h
      DDVP_VBINOINTERLEAVE equ 00004000h
      DDVP_HARDWAREDEINTERLACE equ 00008000h
      DDVPFORMAT_VIDEO equ 00000001h
      DDVPFORMAT_VBI equ 00000002h
      DDVPTARGET_VIDEO equ 00000001h
      DDVPTARGET_VBI equ 00000002h
      DDVPWAIT_BEGIN equ 00000001h
      DDVPWAIT_END equ 00000002h
      DDVPWAIT_LINE equ 00000003h
      DDVPFLIP_VIDEO equ 00000001h
      DDVPFLIP_VBI equ 00000002h
      DDVPSQ_NOSIGNAL equ 00000001h
      DDVPSQ_SIGNALOK equ 00000002h
      DDVPB_VIDEOPORT equ 00000001h
      DDVPB_OVERLAY equ 00000002h
      DDVPB_TYPE equ 00000004h
      DDVPBCAPS_SOURCE equ 00000001h
      DDVPBCAPS_DESTINATION equ 00000002h
      DDVPCREATE_VBIONLY equ 00000001h
      DDVPCREATE_VIDEOONLY equ 00000002h
      DDVPSTATUS_VBIONLY equ 00000001h
      DDVPSTATUS_VIDEOONLY equ 00000002h
      ;[...]
    endif
  endif
endif
