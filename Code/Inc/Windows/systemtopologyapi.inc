;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\systemtopologyapi.h
;             Created on (UTC) 27/11/2026 12:29:30
;             Last modified on (UTC) 11/09/2021 15:27:36

ifndef _SYSTEMTOPOLOGY_H_
  _SYSTEMTOPOLOGY_H_ equ <>
  include apiset.inc
  include apisetcconv.inc
  include minwindef.inc
  include minwinbase.inc
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, GetNumaHighestNodeNumber, WIN_STD_CALL_CONV,, <:PULONG>, 4
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    if _WIN32_WINNT ge 0601h
      @DefProto DllImport, GetNumaNodeProcessorMaskEx, WIN_STD_CALL_CONV,, <:USHORT, :PGROUP_AFFINITY>, 8
    endif
    if (_WIN32_WINNT ge _WIN32_WINNT_WIN10_FE)
      @DefProto DllImport, GetNumaNodeProcessorMask2, WIN_STD_CALL_CONV,, <:USHORT, :PGROUP_AFFINITY, :USHORT, :PUSHORT>, 16
    endif
    if _WIN32_WINNT ge 0601h
      @DefProto DllImport, GetNumaProximityNodeEx, WIN_STD_CALL_CONV,, <:ULONG, :PUSHORT>, 8
    endif
  endif
  ;[...]
endif
