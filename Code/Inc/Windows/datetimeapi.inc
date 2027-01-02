;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\datetimeapi.h
;             Created on (UTC) 27/11/2026 12:29:15
;             Last modified on (UTC) 11/09/2021 15:27:42

ifndef _DATETIMEAPI_H_
  _DATETIMEAPI_H_ equ <>
  include apiset.inc
  include apisetcconv.inc
  include minwindef.inc
  include minwinbase.inc
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, GetDateFormatA, WIN_STD_CALL_CONV,, <:LCID, :DWORD, :ptr SYSTEMTIME, :LPCSTR, :LPSTR, :SDWORD>, 24
    @DefProto DllImport, GetDateFormatW, WIN_STD_CALL_CONV,, <:LCID, :DWORD, :ptr SYSTEMTIME, :LPCWSTR, :LPWSTR, :SDWORD>, 24
    ifdef UNICODE
      GetDateFormat equ <GetDateFormatW>
    else
      ifndef GetDateFormat
      GetDateFormat equ <GetDateFormatA>
      endif
    endif
    @DefProto DllImport, GetTimeFormatA, WIN_STD_CALL_CONV,, <:LCID, :DWORD, :ptr SYSTEMTIME, :LPCSTR, :LPSTR, :SDWORD>, 24
    @DefProto DllImport, GetTimeFormatW, WIN_STD_CALL_CONV,, <:LCID, :DWORD, :ptr SYSTEMTIME, :LPCWSTR, :LPWSTR, :SDWORD>, 24
    ifdef UNICODE
      GetTimeFormat equ <GetTimeFormatW>
    else
      ifndef GetTimeFormat
      GetTimeFormat equ <GetTimeFormatA>
      endif
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, GetTimeFormatEx, WIN_STD_CALL_CONV,, <:LPCWSTR, :DWORD, :ptr SYSTEMTIME, :LPCWSTR, :LPWSTR, :SDWORD>, 24
    @DefProto DllImport, GetDateFormatEx, WIN_STD_CALL_CONV,, <:LPCWSTR, :DWORD, :ptr SYSTEMTIME, :LPCWSTR, :LPWSTR, :SDWORD, :LPCWSTR>, 28
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    GetDurationFormatEx_DEFINED equ <>
    @DefProto DllImport, GetDurationFormatEx, WIN_STD_CALL_CONV,, <:LPCWSTR, :DWORD, :ptr SYSTEMTIME, :ULONGLONG, :LPCWSTR, :LPWSTR, :SDWORD>, 32
  endif
  ;[...]
endif
