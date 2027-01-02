;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 16:42:51
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\shtypes.h
;             Created on (UTC) 11/09/2021 17:32:34
;             Last modified on (UTC) 11/09/2021 17:32:34

ifndef __REQUIRED_RPCNDR_H_VERSION__
  ifndef __REQUIRED_RPCNDR_H_VERSION__
  __REQUIRED_RPCNDR_H_VERSION__ equ 500
  endif
endif
ifndef __REQUIRED_RPCSAL_H_VERSION__
  ifndef __REQUIRED_RPCSAL_H_VERSION__
  __REQUIRED_RPCSAL_H_VERSION__ equ 100
  endif
endif
include rpc.inc
include rpcndr.inc
ifndef __RPCNDR_H_VERSION__
  .err <this stub requires an updated version of < rpcndr.h >>
endif
ifndef __shtypes_h__
  __shtypes_h__ equ <>
  ifndef DECLSPEC_XFGVIRT
    ;[...]
    DECLSPEC_XFGVIRT macro base, func
      exitm <>
    endm
  endif
  include wtypes.inc
  include unknwn.inc
  ;[...]
  ifndef DUMMYUNIONNAME
    ifdef NONAMELESSUNION
      ifndef DUMMYUNIONNAME
      DUMMYUNIONNAME equ <u>
      endif
      ifndef DUMMYUNIONNAME2
      DUMMYUNIONNAME2 equ <u2>
      endif
      ifndef DUMMYUNIONNAME3
      DUMMYUNIONNAME3 equ <u3>
      endif
      ifndef DUMMYUNIONNAME4
      DUMMYUNIONNAME4 equ <u4>
      endif
      ifndef DUMMYUNIONNAME5
      DUMMYUNIONNAME5 equ <u5>
      endif
    else
      ifndef DUMMYUNIONNAME
      DUMMYUNIONNAME equ <>
      endif
      ifndef DUMMYUNIONNAME2
      DUMMYUNIONNAME2 equ <>
      endif
      ifndef DUMMYUNIONNAME3
      DUMMYUNIONNAME3 equ <>
      endif
      ifndef DUMMYUNIONNAME4
      DUMMYUNIONNAME4 equ <>
      endif
      ifndef DUMMYUNIONNAME5
      DUMMYUNIONNAME5 equ <>
      endif
    endif
  endif
  @PackPush 1
  SHITEMID struct @Align
    cb USHORT ?
    abID BYTE 1 dup (?)
  SHITEMID ends
  _SHITEMID typedef SHITEMID
  @PackPop
  if Defined(_M_IX86)
    __unaligned equ <>
  endif
  LPSHITEMID typedef ptr SHITEMID
  LPCSHITEMID typedef ptr SHITEMID
  @PackPush 1
  ITEMIDLIST struct @Align
    mkid SHITEMID <>
  ITEMIDLIST ends
  _ITEMIDLIST typedef ITEMIDLIST
  ;[...]
  ITEMIDLIST_RELATIVE typedef ITEMIDLIST
  ITEMID_CHILD typedef ITEMIDLIST
  ITEMIDLIST_ABSOLUTE typedef ITEMIDLIST
  @PackPop
  wirePIDL typedef ptr BYTE_BLOB
  LPITEMIDLIST typedef ptr ITEMIDLIST
  LPCITEMIDLIST typedef ptr ITEMIDLIST
  PIDLIST_ABSOLUTE equ <LPITEMIDLIST>
  PCIDLIST_ABSOLUTE equ <LPCITEMIDLIST>
  PCUIDLIST_ABSOLUTE equ <LPCITEMIDLIST>
  PIDLIST_RELATIVE equ <LPITEMIDLIST>
  PCIDLIST_RELATIVE equ <LPCITEMIDLIST>
  PUIDLIST_RELATIVE equ <LPITEMIDLIST>
  PCUIDLIST_RELATIVE equ <LPCITEMIDLIST>
  PITEMID_CHILD equ <LPITEMIDLIST>
  PCITEMID_CHILD equ <LPCITEMIDLIST>
  PUITEMID_CHILD equ <LPITEMIDLIST>
  PCUITEMID_CHILD equ <LPCITEMIDLIST>
  PCUITEMID_CHILD_ARRAY typedef ptr LPCITEMIDLIST
  PCUIDLIST_RELATIVE_ARRAY typedef ptr LPCITEMIDLIST
  PCIDLIST_ABSOLUTE_ARRAY typedef ptr LPCITEMIDLIST
  PCUIDLIST_ABSOLUTE_ARRAY typedef ptr LPCITEMIDLIST
  STRRET_TYPE typedef SDWORD
  STRRET_WSTR equ 0
  STRRET_OFFSET equ 1h
  STRRET_CSTR equ 2h
  tagSTRRET_TYPE typedef STRRET_TYPE

  @PackPush 8
  STRRET struct @Align
    uType UINT ?
    align TARGET_BITNESS/8
    union
      pOleStr LPWSTR ?
      uOffset UINT ?
      cStr SBYTE 260 dup (?)
    ends
  STRRET ends
  _STRRET typedef STRRET
  @PackPop
  LPSTRRET typedef ptr STRRET
  @PackPush 1
  SHELLDETAILS struct @Align
    fmt SDWORD ?
    cxChar SDWORD ?
    str_ STRRET <>
  SHELLDETAILS ends
  _SHELLDETAILS typedef SHELLDETAILS
  LPSHELLDETAILS typedef ptr SHELLDETAILS
  @PackPop
  if (_WIN32_IE ge _WIN32_IE_IE60SP2)
    PERCEIVED typedef SDWORD
    PERCEIVED_TYPE_FIRST equ -3
    PERCEIVED_TYPE_CUSTOM equ -3
    PERCEIVED_TYPE_UNSPECIFIED equ -2
    PERCEIVED_TYPE_FOLDER equ -1
    PERCEIVED_TYPE_UNKNOWN equ 0
    PERCEIVED_TYPE_TEXT equ 1
    PERCEIVED_TYPE_IMAGE equ 2
    PERCEIVED_TYPE_AUDIO equ 3
    PERCEIVED_TYPE_VIDEO equ 4
    PERCEIVED_TYPE_COMPRESSED equ 5
    PERCEIVED_TYPE_DOCUMENT equ 6
    PERCEIVED_TYPE_SYSTEM equ 7
    PERCEIVED_TYPE_APPLICATION equ 8
    PERCEIVED_TYPE_GAMEMEDIA equ 9
    PERCEIVED_TYPE_CONTACTS equ 10
    PERCEIVED_TYPE_LAST equ 10
    tagPERCEIVED typedef PERCEIVED

    PERCEIVEDFLAG_UNDEFINED equ 0000h
    PERCEIVEDFLAG_SOFTCODED equ 0001h
    PERCEIVEDFLAG_HARDCODED equ 0002h
    PERCEIVEDFLAG_NATIVESUPPORT equ 0004h
    PERCEIVEDFLAG_GDIPLUS equ 0010h
    PERCEIVEDFLAG_WMSDK equ 0020h
    PERCEIVEDFLAG_ZIPFOLDER equ 0040h
    PERCEIVEDFLAG typedef DWORD
  endif
  if (NTDDI_VERSION ge NTDDI_VISTA)
    COMDLG_FILTERSPEC struct @Align
      pszName LPCWSTR ?
      pszSpec LPCWSTR ?
    COMDLG_FILTERSPEC ends
    _COMDLG_FILTERSPEC typedef COMDLG_FILTERSPEC
  endif
  KNOWNFOLDERID typedef GUID
  ;[...]
  REFKNOWNFOLDERID typedef ptr KNOWNFOLDERID
  KF_REDIRECT_FLAGS typedef DWORD
  FOLDERTYPEID typedef GUID
  REFFOLDERTYPEID typedef ptr FOLDERTYPEID
  TASKOWNERID typedef GUID
  REFTASKOWNERID typedef ptr TASKOWNERID
  ELEMENTID typedef GUID
  REFELEMENTID typedef ptr ELEMENTID
  ifndef LF_FACESIZE
    LOGFONTA struct @Align
      lfHeight LONG ?
      lfWidth LONG ?
      lfEscapement LONG ?
      lfOrientation LONG ?
      lfWeight LONG ?
      lfItalic BYTE ?
      lfUnderline BYTE ?
      lfStrikeOut BYTE ?
      lfCharSet BYTE ?
      lfOutPrecision BYTE ?
      lfClipPrecision BYTE ?
      lfQuality BYTE ?
      lfPitchAndFamily BYTE ?
      lfFaceName CHAR 32 dup (?)
    LOGFONTA ends
    tagLOGFONTA typedef LOGFONTA
    LOGFONTW struct @Align
      lfHeight LONG ?
      lfWidth LONG ?
      lfEscapement LONG ?
      lfOrientation LONG ?
      lfWeight LONG ?
      lfItalic BYTE ?
      lfUnderline BYTE ?
      lfStrikeOut BYTE ?
      lfCharSet BYTE ?
      lfOutPrecision BYTE ?
      lfClipPrecision BYTE ?
      lfQuality BYTE ?
      lfPitchAndFamily BYTE ?
      lfFaceName WCHAR 32 dup (?)
    LOGFONTW ends
    tagLOGFONTW typedef LOGFONTW
    LOGFONT typedef LOGFONTW
  endif
  SHCOLSTATE typedef SDWORD
  SHCOLSTATE_DEFAULT equ 0
  SHCOLSTATE_TYPE_STR equ 1h
  SHCOLSTATE_TYPE_INT equ 2h
  SHCOLSTATE_TYPE_DATE equ 3h
  SHCOLSTATE_TYPEMASK equ 0fh
  SHCOLSTATE_ONBYDEFAULT equ 10h
  SHCOLSTATE_SLOW equ 20h
  SHCOLSTATE_EXTENDED equ 40h
  SHCOLSTATE_SECONDARYUI equ 80h
  SHCOLSTATE_HIDDEN equ 100h
  SHCOLSTATE_PREFER_VARCMP equ 200h
  SHCOLSTATE_PREFER_FMTCMP equ 400h
  SHCOLSTATE_NOSORTBYFOLDERNESS equ 800h
  SHCOLSTATE_VIEWONLY equ 10000h
  SHCOLSTATE_BATCHREAD equ 20000h
  SHCOLSTATE_NO_GROUPBY equ 40000h
  SHCOLSTATE_FIXED_WIDTH equ 1000h
  SHCOLSTATE_NODPISCALE equ 2000h
  SHCOLSTATE_FIXED_RATIO equ 4000h
  SHCOLSTATE_DISPLAYMASK equ 0f000h
  tagSHCOLSTATE typedef SHCOLSTATE

  SHCOLSTATEF typedef DWORD
  SHCOLUMNID typedef PROPERTYKEY
  LPCSHCOLUMNID typedef ptr SHCOLUMNID
  DEVICE_SCALE_FACTOR typedef SDWORD
  DEVICE_SCALE_FACTOR_INVALID equ 0
  SCALE_100_PERCENT equ 100
  SCALE_120_PERCENT equ 120
  SCALE_125_PERCENT equ 125
  SCALE_140_PERCENT equ 140
  SCALE_150_PERCENT equ 150
  SCALE_160_PERCENT equ 160
  SCALE_175_PERCENT equ 175
  SCALE_180_PERCENT equ 180
  SCALE_200_PERCENT equ 200
  SCALE_225_PERCENT equ 225
  SCALE_250_PERCENT equ 250
  SCALE_300_PERCENT equ 300
  SCALE_350_PERCENT equ 350
  SCALE_400_PERCENT equ 400
  SCALE_450_PERCENT equ 450
  SCALE_500_PERCENT equ 500

  externdef __MIDL_itf_shtypes_0000_0000_v0_0_c_ifspec:RPC_IF_HANDLE
  externdef __MIDL_itf_shtypes_0000_0000_v0_0_s_ifspec:RPC_IF_HANDLE
  ;[...]
endif
