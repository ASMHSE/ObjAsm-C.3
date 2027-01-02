;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\shared\guiddef.h
;             Created on (UTC) 27/11/2026 12:29:06
;             Last modified on (UTC) 21/06/2021 15:58:20

ifndef GUID_DEFINED
  GUID_DEFINED equ <>
  ;[...]
  GUID struct
    Data1 DWORD ?
    Data2 WORD ?
    Data3 WORD ?
    Data4 BYTE 8 dup (?)
  GUID ends
  _GUID typedef GUID
endif
ifndef FAR_
  ifndef FAR_
  FAR_ equ <>
  endif
  ;[...]
endif
ifndef DECLSPEC_SELECTANY
  ifndef DECLSPEC_SELECTANY
  DECLSPEC_SELECTANY equ <__declspec(selectany)>
  endif
  ;[...]
endif
ifndef EXTERN_C
  ;[...]
  ifndef EXTERN_C
  EXTERN_C equ <extern>
  endif
endif
ifdef DEFINE_GUID
endif
ifdef INITGUID
  ;DEFINE_GUID: see WinAsm.inc
else
  ;DEFINE_GUID: see WinAsm.inc
endif
;DEFINE_OLEGUID: see WinAsm.inc
ifndef _GUIDDEF_H_
  _GUIDDEF_H_ equ <>
  ifndef __LPGUID_DEFINED__
    __LPGUID_DEFINED__ equ <>
    LPGUID typedef ptr GUID
  endif
  ifndef __LPCGUID_DEFINED__
    __LPCGUID_DEFINED__ equ <>
    LPCGUID typedef ptr GUID
  endif
  ifndef __IID_DEFINED__
    __IID_DEFINED__ equ <>
    IID typedef GUID
    LPIID typedef ptr IID
    IID_NULL equ <GUID_NULL>
    IsEqualIID macro riid1, riid2
      exitm <IsEqualGUID(riid1, riid2)>
    endm
    CLSID typedef GUID
    LPCLSID typedef ptr CLSID
    CLSID_NULL equ <GUID_NULL>
    IsEqualCLSID macro rclsid1, rclsid2
      exitm <IsEqualGUID(rclsid1, rclsid2)>
    endm
    FMTID typedef GUID
    LPFMTID typedef ptr FMTID
    FMTID_NULL equ <GUID_NULL>
    IsEqualFMTID macro rfmtid1, rfmtid2
      exitm <IsEqualGUID(rfmtid1, rfmtid2)>
    endm
    ifdef __midl_proxy
      __MIDL_CONST equ <>
    else
      ifndef __MIDL_CONST
      __MIDL_CONST equ <const>
      endif
    endif
    ifndef _REFGUID_DEFINED
      _REFGUID_DEFINED equ <>
      ;[...]
      ;REFGUID: see WinAsm.inc
    endif
    ifndef _REFIID_DEFINED
      _REFIID_DEFINED equ <>
      ;[...]
      ;REFIID: see WinAsm.inc
    endif
    ifndef _REFCLSID_DEFINED
      _REFCLSID_DEFINED equ <>
      ;[...]
      ;REFCLSID: see WinAsm.inc
    endif
    ifndef _REFFMTID_DEFINED
      _REFFMTID_DEFINED equ <>
      ;[...]
      ;REFFMTID: see WinAsm.inc
    endif
  endif
  if  not Defined(_SYS_GUID_OPERATORS_)
    _SYS_GUID_OPERATORS_ equ <>
    include string.inc ;string.h (Header Mapping)
    ;[...]
    InlineIsEqualGUID macro rguid1, rguid2
      exitm <((rguid1) [ 0 ] eq (rguid2) [ 0 ] and (rguid1) [ 1 ] eq (rguid2) [ 1 ] and (rguid1) [ 2 ] eq (rguid2) [ 2 ] and (rguid1) [ 3 ] eq (rguid2) [ 3 ])>
    endm
    IsEqualGUID macro rguid1, rguid2
      exitm <(0 eq memcmp (rguid1, rguid2, sizeof(GUID)))>
    endm
    ifdef __INLINE_ISEQUAL_GUID
      ifndef IsEqualGUID
      IsEqualGUID macro rguid1, rguid2
        exitm <InlineIsEqualGUID(rguid1, rguid2)>
      endm
      endif
    endif
    IsEqualIID macro riid1, riid2
      exitm <IsEqualGUID(riid1, riid2)>
    endm
    IsEqualCLSID macro rclsid1, rclsid2
      exitm <IsEqualGUID(rclsid1, rclsid2)>
    endm
    if  not Defined(_SYS_GUID_OPERATOR_EQ_) and  not Defined(_NO_SYS_GUID_OPERATOR_EQ_)
      _SYS_GUID_OPERATOR_EQ_ equ <>
      ;[...]
    endif
  endif
endif
