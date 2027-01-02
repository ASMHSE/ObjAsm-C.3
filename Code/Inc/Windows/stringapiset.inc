;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\stringapiset.h
;             Created on (UTC) 27/11/2026 12:29:30
;             Last modified on (UTC) 11/09/2021 15:27:42

ifndef _APISETSTRING_
  _APISETSTRING_ equ <>
  include apiset.inc
  include apisetcconv.inc
  include minwindef.inc
  include winnls.inc
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_APP or WINAPI_PARTITION_GAMES)
    if (WINVER ge 0600h)
      @DefProto DllImport, CompareStringEx, WIN_STD_CALL_CONV,, <:LPCWSTR, :DWORD, :LPCWCH, :SDWORD, :LPCWCH, :SDWORD, :LPNLSVERSIONINFO, :LPVOID, :LPARAM>, 36
      @DefProto DllImport, CompareStringOrdinal, WIN_STD_CALL_CONV,, <:LPCWCH, :SDWORD, :LPCWCH, :SDWORD, :BOOL>, 20
    endif
    @DefProto DllImport, CompareStringW, WIN_STD_CALL_CONV,, <:LCID, :DWORD, :PCNZWCH, :SDWORD, :PCNZWCH, :SDWORD>, 24
    ifdef UNICODE
      CompareString equ <CompareStringW>
    endif
    @DefProto DllImport, FoldStringW, WIN_STD_CALL_CONV,, <:DWORD, :LPCWCH, :SDWORD, :LPWSTR, :SDWORD>, 20
    ifdef UNICODE
      FoldString equ <FoldStringW>
    endif
    @DefProto DllImport, GetStringTypeExW, WIN_STD_CALL_CONV,, <:LCID, :DWORD, :LPCWCH, :SDWORD, :LPWORD>, 20
    ifdef UNICODE
      GetStringTypeEx equ <GetStringTypeExW>
    endif
    @DefProto DllImport, GetStringTypeW, WIN_STD_CALL_CONV,, <:DWORD, :LPCWCH, :SDWORD, :LPWORD>, 16
    @DefProto DllImport, MultiByteToWideChar, WIN_STD_CALL_CONV,, <:UINT, :DWORD, :LPCCH, :SDWORD, :LPWSTR, :SDWORD>, 24
    @DefProto DllImport, WideCharToMultiByte, WIN_STD_CALL_CONV,, <:UINT, :DWORD, :LPCWCH, :SDWORD, :LPSTR, :SDWORD, :LPCCH, :LPBOOL>, 32
  endif
  ;[...]
endif
