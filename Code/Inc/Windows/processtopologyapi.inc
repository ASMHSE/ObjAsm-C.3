;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\processtopologyapi.h
;             Created on (UTC) 27/11/2026 12:29:27
;             Last modified on (UTC) 11/09/2021 15:27:36

ifndef _PROCESSTOPOLOGYAPI_H_
  _PROCESSTOPOLOGYAPI_H_ equ <>
  include apiset.inc
  include apisetcconv.inc
  include minwindef.inc
  include minwinbase.inc
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    if (_WIN32_WINNT ge 0601h)
      @DefProto DllImport, GetProcessGroupAffinity, WIN_STD_CALL_CONV,, <:HANDLE, :PUSHORT, :PUSHORT>, 12
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    if (_WIN32_WINNT ge 0601h)
      @DefProto DllImport, GetThreadGroupAffinity, WIN_STD_CALL_CONV,, <:HANDLE, :PGROUP_AFFINITY>, 8
      @DefProto DllImport, SetThreadGroupAffinity, WIN_STD_CALL_CONV,, <:HANDLE, :ptr GROUP_AFFINITY, :PGROUP_AFFINITY>, 12
    endif
  endif
  ;[...]
endif
