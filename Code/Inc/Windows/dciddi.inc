;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\shared\dciddi.h
;             Created on (UTC) 27/11/2026 12:29:06
;             Last modified on (UTC) 21/06/2021 16:00:22

ifndef _INC_DCIDDI
  _INC_DCIDDI equ <>
  include winapifamily.inc
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    ifndef DCICOMMAND
    DCICOMMAND equ 3075
    endif
    DCI_VERSION equ 0100h
    DCICREATEPRIMARYSURFACE equ 1
    DCICREATEOFFSCREENSURFACE equ 2
    DCICREATEOVERLAYSURFACE equ 3
    DCIENUMSURFACE equ 4
    DCIESCAPE equ 5
    DCI_OK equ 0
    DCI_FAIL_GENERIC equ -1
    DCI_FAIL_UNSUPPORTEDVERSION equ -2
    DCI_FAIL_INVALIDSURFACE equ -3
    DCI_FAIL_UNSUPPORTED equ -4
    DCI_ERR_CURRENTLYNOTAVAIL equ -5
    DCI_ERR_INVALIDRECT equ -6
    DCI_ERR_UNSUPPORTEDFORMAT equ -7
    DCI_ERR_UNSUPPORTEDMASK equ -8
    DCI_ERR_TOOBIGHEIGHT equ -9
    DCI_ERR_TOOBIGWIDTH equ -10
    DCI_ERR_TOOBIGSIZE equ -11
    DCI_ERR_OUTOFMEMORY equ -12
    DCI_ERR_INVALIDPOSITION equ -13
    DCI_ERR_INVALIDSTRETCH equ -14
    DCI_ERR_INVALIDCLIPLIST equ -15
    DCI_ERR_SURFACEISOBSCURED equ -16
    DCI_ERR_XALIGN equ -17
    DCI_ERR_YALIGN equ -18
    DCI_ERR_XYALIGN equ -19
    DCI_ERR_WIDTHALIGN equ -20
    DCI_ERR_HEIGHTALIGN equ -21
    DCI_STATUS_POINTERCHANGED equ 1
    DCI_STATUS_STRIDECHANGED equ 2
    DCI_STATUS_FORMATCHANGED equ 4
    DCI_STATUS_SURFACEINFOCHANGED equ 8
    DCI_STATUS_CHROMAKEYCHANGED equ 16
    DCI_STATUS_WASSTILLDRAWING equ 32
    DCI_SUCCESS macro error_
      exitm <(((DCIRVAL) error_) ge 0)>
    endm
    DCI_SURFACE_TYPE equ 0000000Fh
    DCI_PRIMARY equ 00000000h
    DCI_OFFSCREEN equ 00000001h
    DCI_OVERLAY equ 00000002h
    DCI_VISIBLE equ 00000010h
    DCI_CHROMAKEY equ 00000020h
    DCI_1632_ACCESS equ 00000040h
    DCI_DWORDSIZE equ 00000080h
    DCI_DWORDALIGN equ 00000100h
    DCI_WRITEONLY equ 00000200h
    DCI_ASYNC equ 00000400h
    DCI_CAN_STRETCHX equ 00001000h
    DCI_CAN_STRETCHY equ 00002000h
    DCI_CAN_STRETCHXY equ (DCI_CAN_STRETCHX or DCI_CAN_STRETCHY)
    DCI_CAN_STRETCHXN equ 00004000h
    DCI_CAN_STRETCHYN equ 00008000h
    DCI_CAN_STRETCHXYN equ (DCI_CAN_STRETCHXN or DCI_CAN_STRETCHYN)
    DCI_CANOVERLAY equ 00010000h
    if (WINVER lt 0400h)
      ifndef RDH_RECTANGLES
        RECTL struct
          left LONG ?
          top LONG ?
          right LONG ?
          bottom LONG ?
        RECTL ends
        tagRECTL typedef RECTL
        PRECTL typedef ptr RECTL
        NPRECTL typedef ptr RECTL
        LPRECTL typedef ptr RECTL
        LPCRECTL typedef ptr RECTL
        ifndef RDH_RECTANGLES
        RDH_RECTANGLES equ 0
        endif
        RGNDATAHEADER struct
          dwSize DWORD ?
          iType DWORD ?
          nCount DWORD ?
          nRgnSize DWORD ?
          rcBound RECTL <>
        RGNDATAHEADER ends
        tagRGNDATAHEADER typedef RGNDATAHEADER
        PRGNDATAHEADER typedef ptr RGNDATAHEADER
        NPRGNDATAHEADER typedef ptr RGNDATAHEADER
        LPRGNDATAHEADER typedef ptr RGNDATAHEADER
        LPCRGNDATAHEADER typedef ptr RGNDATAHEADER
        RGNDATA struct
          rdh RGNDATAHEADER <>
          Buffer SBYTE 1 dup (?)
        RGNDATA ends
        tagRGNDATA typedef RGNDATA
        PRGNDATA typedef ptr RGNDATA
        NPRGNDATA typedef ptr RGNDATA
        LPRGNDATA typedef ptr RGNDATA
        LPCRGNDATA typedef ptr RGNDATA
      endif
    endif
    DCIRVAL typedef SDWORD
    DCICMD struct
      dwCommand DWORD ?
      dwParam1 DWORD ?
      dwParam2 DWORD ?
      dwVersion DWORD ?
      dwReserved DWORD ?
    DCICMD ends
    _DCICMD typedef DCICMD
    DCICREATEINPUT struct
      cmd DCICMD <>
      dwCompression DWORD ?
      dwMask DWORD 3 dup (?)
      dwWidth DWORD ?
      dwHeight DWORD ?
      dwDCICaps DWORD ?
      dwBitCount DWORD ?
      lpSurface LPVOID ?
    DCICREATEINPUT ends
    _DCICREATEINPUT typedef DCICREATEINPUT
    LPDCICREATEINPUT typedef ptr DCICREATEINPUT
    DCISURFACEINFO struct
      dwSize DWORD ?
      dwDCICaps DWORD ?
      dwCompression DWORD ?
      dwMask DWORD 3 dup (?)
      dwWidth DWORD ?
      dwHeight DWORD ?
      lStride LONG ?
      dwBitCount DWORD ?
      dwOffSurface ULONG_PTR ?
      wSelSurface WORD ?
      wReserved WORD ?
      dwReserved1 DWORD ?
      dwReserved2 DWORD ?
      dwReserved3 DWORD ?
      TYPE_DCISURFACEINFO_BeginAccess typedef proto WIN_STD_CALL_CONV :LPVOID, :LPRECT
      PDCISURFACEINFO_BeginAccess typedef ptr TYPE_DCISURFACEINFO_BeginAccess
      BeginAccess PDCISURFACEINFO_BeginAccess ?
      TYPE_DCISURFACEINFO_EndAccess typedef proto WIN_STD_CALL_CONV :LPVOID
      PDCISURFACEINFO_EndAccess typedef ptr TYPE_DCISURFACEINFO_EndAccess
      EndAccess PDCISURFACEINFO_EndAccess ?
      TYPE_DCISURFACEINFO_DestroySurface typedef proto WIN_STD_CALL_CONV :LPVOID
      PDCISURFACEINFO_DestroySurface typedef ptr TYPE_DCISURFACEINFO_DestroySurface
      DestroySurface PDCISURFACEINFO_DestroySurface ?
    DCISURFACEINFO ends
    _DCISURFACEINFO typedef DCISURFACEINFO
    LPDCISURFACEINFO typedef ptr DCISURFACEINFO
    TYPE_ENUM_CALLBACK typedef proto WIN_STD_CALL_CONV :LPDCISURFACEINFO, :LPVOID
    ENUM_CALLBACK typedef ptr TYPE_ENUM_CALLBACK

    DCIENUMINPUT struct
      cmd DCICMD <>
      rSrc RECT <>
      rDst RECT <>
      TYPE_DCIENUMINPUT_EnumCallback typedef proto WIN_STD_CALL_CONV :LPDCISURFACEINFO, :LPVOID
      PDCIENUMINPUT_EnumCallback typedef ptr TYPE_DCIENUMINPUT_EnumCallback
      EnumCallback PDCIENUMINPUT_EnumCallback ?
      lpContext LPVOID ?
    DCIENUMINPUT ends
    _DCIENUMINPUT typedef DCIENUMINPUT
    LPDCIENUMINPUT typedef ptr DCIENUMINPUT
    DCIPRIMARY typedef DCISURFACEINFO
    LPDCIPRIMARY typedef ptr DCISURFACEINFO
    DCIOFFSCREEN struct
      dciInfo DCISURFACEINFO <>
      TYPE_DCIOFFSCREEN_Draw typedef proto WIN_STD_CALL_CONV :LPVOID
      PDCIOFFSCREEN_Draw typedef ptr TYPE_DCIOFFSCREEN_Draw
      Draw PDCIOFFSCREEN_Draw ?
      TYPE_DCIOFFSCREEN_SetClipList typedef proto WIN_STD_CALL_CONV :LPVOID, :LPRGNDATA
      PDCIOFFSCREEN_SetClipList typedef ptr TYPE_DCIOFFSCREEN_SetClipList
      SetClipList PDCIOFFSCREEN_SetClipList ?
      TYPE_DCIOFFSCREEN_SetDestination typedef proto WIN_STD_CALL_CONV :LPVOID, :LPRECT, :LPRECT
      PDCIOFFSCREEN_SetDestination typedef ptr TYPE_DCIOFFSCREEN_SetDestination
      SetDestination PDCIOFFSCREEN_SetDestination ?
    DCIOFFSCREEN ends
    _DCIOFFSCREEN typedef DCIOFFSCREEN
    LPDCIOFFSCREEN typedef ptr DCIOFFSCREEN
    DCIOVERLAY struct
      dciInfo DCISURFACEINFO <>
      dwChromakeyValue DWORD ?
      dwChromakeyMask DWORD ?
    DCIOVERLAY ends
    _DCIOVERLAY typedef DCIOVERLAY
    LPDCIOVERLAY typedef ptr DCIOVERLAY
    ifndef YVU9
      YVU9 equ mmioFOURCC(059h, 056h, 055h, 039h)
    endif
    ifndef Y411
      Y411 equ mmioFOURCC(059h, 034h, 031h, 031h)
    endif
    ifndef YUY2
      YUY2 equ mmioFOURCC(059h, 055h, 059h, 032h)
    endif
    ifndef YVYU
      YVYU equ mmioFOURCC(059h, 056h, 059h, 055h)
    endif
    ifndef UYVY
      UYVY equ mmioFOURCC(055h, 059h, 056h, 059h)
    endif
    ifndef Y211
      Y211 equ mmioFOURCC(059h, 032h, 031h, 031h)
    endif
  endif
  ;[...]
endif
