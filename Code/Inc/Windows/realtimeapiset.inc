;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\realtimeapiset.h
;             Created on (UTC) 27/11/2026 12:29:27
;             Last modified on (UTC) 11/09/2021 15:27:42

ifndef _APISETREALTIME_
  _APISETREALTIME_ equ <>
  include apiset.inc
  include apisetcconv.inc
  include minwindef.inc
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    if (_WIN32_WINNT ge 0600h)
      @DefProto DllImport, QueryThreadCycleTime, WIN_STD_CALL_CONV,, <:HANDLE, :PULONG64>, 8
      @DefProto DllImport, QueryProcessCycleTime, WIN_STD_CALL_CONV,, <:HANDLE, :PULONG64>, 8
      @DefProto DllImport, QueryIdleProcessorCycleTime, WIN_STD_CALL_CONV,, <:PULONG, :PULONG64>, 8
    endif
    if (_WIN32_WINNT ge 0601h)
      @DefProto DllImport, QueryIdleProcessorCycleTimeEx, WIN_STD_CALL_CONV,, <:USHORT, :PULONG, :PULONG64>, 12
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
    @DefProto DllImport, QueryInterruptTimePrecise, WIN_STD_CALL_CONV,, <:PULONGLONG>, 4
    @DefProto DllImport, QueryUnbiasedInterruptTimePrecise, WIN_STD_CALL_CONV,, <:PULONGLONG>, 4
    @DefProto DllImport, QueryInterruptTime, WIN_STD_CALL_CONV,, <:PULONGLONG>, 4
    if (_WIN32_WINNT ge 0601h)
      @DefProto DllImport, QueryUnbiasedInterruptTime, WIN_STD_CALL_CONV,, <:PULONGLONG>, 4
    endif
    @DefProto DllImport, QueryAuxiliaryCounterFrequency, WIN_STD_CALL_CONV,, <:PULONGLONG>, 4
    @DefProto DllImport, ConvertAuxiliaryCounterToPerformanceCounter, WIN_STD_CALL_CONV,, <:ULONGLONG, :PULONGLONG, :PULONGLONG>, 16
    @DefProto DllImport, ConvertPerformanceCounterToAuxiliaryCounter, WIN_STD_CALL_CONV,, <:ULONGLONG, :PULONGLONG, :PULONGLONG>, 16
  endif
  ;[...]
endif
