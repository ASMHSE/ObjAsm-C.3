;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\profileapi.h
;             Created on (UTC) 27/11/2026 12:29:27
;             Last modified on (UTC) 11/09/2021 15:27:42

ifndef _PROFILEAPI_H_
  _PROFILEAPI_H_ equ <>
  include apiset.inc
  include apisetcconv.inc
  include minwindef.inc
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, QueryPerformanceCounter, WIN_STD_CALL_CONV,, <:ptr LARGE_INTEGER>, 4
    @DefProto DllImport, QueryPerformanceFrequency, WIN_STD_CALL_CONV,, <:ptr LARGE_INTEGER>, 4
  endif
  ;[...]
endif
