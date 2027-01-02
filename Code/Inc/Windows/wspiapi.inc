;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\wspiapi.h
;             Created on (UTC) 27/11/2026 12:29:36
;             Last modified on (UTC) 01/09/2021 16:15:16

ifndef _WSPIAPI_H_
  _WSPIAPI_H_ equ <>
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    if (NTDDI_VERSION ge NTDDI_WIN2K)
      include stdio.inc ;stdio.h (Header Mapping)
      include stdlib.inc ;stdlib.h (Header Mapping)
      ;include malloc.h ;skipped (Header Mapping)
      include string.inc ;string.h (Header Mapping)
      if Defined(__GOT_SECURE_LIB__) and DefinedValue(__GOT_SECURE_LIB__) ge 200402
        _WSPIAPI_STRCPY_S equ <strcpy_s>
        _WSPIAPI_STRCAT_S equ <strcat_s>
        _WSPIAPI_STRNCPY_S equ <strncpy_s>
        _WSPIAPI_SPRINTF_S_1 equ <sprintf_s>
      else
        ifndef _WSPIAPI_STRCPY_S
        _WSPIAPI_STRCPY_S macro _Dst, _Size, _Src
          exitm <strcpy ((_Dst), (_Src))>
        endm
        endif
        ifndef _WSPIAPI_STRCAT_S
        _WSPIAPI_STRCAT_S macro _Dst, _Size, _Src
          exitm <strcat ((_Dst), (_Src))>
        endm
        endif
        ifndef _WSPIAPI_STRNCPY_S
        _WSPIAPI_STRNCPY_S macro _Dst, _Size, _Src, _Count
          .err <_WSPIAPI_STRNCPY_S: C code, not translated>
          exitm <0>
        endm
        endif
        ifndef _WSPIAPI_SPRINTF_S_1
        _WSPIAPI_SPRINTF_S_1 macro _Dst, _Size, _Format, _Arg1
          exitm <sprintf ((_Dst), (_Format), (_Arg1))>
        endm
        endif
      endif
      if  not Defined(_WSPIAPI_COUNTOF)
        _WSPIAPI_COUNTOF macro _Array
          exitm <(sizeof(_Array) / sizeof(_Array [ 0 ]))>
        endm
        ;[...]
      endif
      WspiapiMalloc macro tSize
        exitm <calloc (1, (tSize))>
      endm
      WspiapiFree macro p
        exitm <free (p)>
      endm
      WspiapiSwap macro a, b, c_
        .err <WspiapiSwap: C code, not translated>
        exitm <0>
      endm
      ifndef getaddrinfo
      getaddrinfo equ <WspiapiGetAddrInfo>
      endif
      ifndef getnameinfo
      getnameinfo equ <WspiapiGetNameInfo>
      endif
      ifndef freeaddrinfo
      freeaddrinfo equ <WspiapiFreeAddrInfo>
      endif
      TYPE_WSPIAPI_PGETADDRINFO typedef proto WIN_STD_CALL_CONV :ptr SBYTE, :ptr SBYTE, :ptr addrinfo, :ptr ptr addrinfo
      WSPIAPI_PGETADDRINFO typedef ptr TYPE_WSPIAPI_PGETADDRINFO

      TYPE_WSPIAPI_PGETNAMEINFO typedef proto WIN_STD_CALL_CONV :ptr sockaddr, :socklen_t, :ptr SBYTE, :size_t, :ptr SBYTE, :size_t, :SDWORD
      WSPIAPI_PGETNAMEINFO typedef ptr TYPE_WSPIAPI_PGETNAMEINFO

      TYPE_WSPIAPI_PFREEADDRINFO typedef proto WIN_STD_CALL_CONV :ptr addrinfo
      WSPIAPI_PFREEADDRINFO typedef ptr TYPE_WSPIAPI_PFREEADDRINFO

      ;[...]
      WspiapiStrdup proto WIN_STD_CALL_CONV :ptr SBYTE
      WspiapiParseV4Address proto WIN_STD_CALL_CONV :ptr SBYTE, :PDWORD
      WspiapiNewAddrInfo proto WIN_STD_CALL_CONV :SDWORD, :SDWORD, :WORD, :DWORD
      WspiapiQueryDNS proto WIN_STD_CALL_CONV :ptr SBYTE, :SDWORD, :SDWORD, :WORD, :ptr SBYTE, :ptr ptr addrinfo
      WspiapiLookupNode proto WIN_STD_CALL_CONV :ptr SBYTE, :SDWORD, :SDWORD, :WORD, :BOOL, :ptr ptr addrinfo
      WspiapiClone proto WIN_STD_CALL_CONV :WORD, :ptr addrinfo
      WspiapiLegacyFreeAddrInfo proto WIN_STD_CALL_CONV :ptr addrinfo
      WspiapiLegacyGetAddrInfo proto WIN_STD_CALL_CONV :ptr SBYTE, :ptr SBYTE, :ptr addrinfo, :ptr ptr addrinfo
      WspiapiLegacyGetNameInfo proto WIN_STD_CALL_CONV :ptr sockaddr, :socklen_t, :ptr SBYTE, :size_t, :ptr SBYTE, :size_t, :SDWORD
      WSPIAPI_FUNCTION struct @Align
        pszName POINTER ?
        pfAddress FARPROC ?
      WSPIAPI_FUNCTION ends
      WSPIAPI_FUNCTION_ARRAY equ <{ "getaddrinfo", (FARPROC) WspiapiLegacyGetAddrInfo, "getnameinfo", (FARPROC) WspiapiLegacyGetNameInfo, "freeaddrinfo", (FARPROC) WspiapiLegacyFreeAddrInfo, }>
      WspiapiLoad proto WIN_STD_CALL_CONV :WORD
      WspiapiGetAddrInfo proto WIN_STD_CALL_CONV :ptr SBYTE, :ptr SBYTE, :ptr addrinfo, :ptr ptr addrinfo
      WspiapiGetNameInfo proto WIN_STD_CALL_CONV :ptr sockaddr, :socklen_t, :ptr SBYTE, :size_t, :ptr SBYTE, :size_t, :SDWORD
      WspiapiFreeAddrInfo proto WIN_STD_CALL_CONV :ptr addrinfo
    endif
  endif
endif
