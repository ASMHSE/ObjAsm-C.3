;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\timeapi.h
;             Created on (UTC) 27/11/2026 12:29:31
;             Last modified on (UTC) 11/09/2021 15:27:52

ifndef _TIMERAPI_H_
  _TIMERAPI_H_ equ <>
  include apiset.inc
  include apisetcconv.inc
  include mmsyscom.inc
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    ifndef MMNOTIMER
      TIMERR_NOERROR equ (0)
      TIMERR_NOCANDO equ (TIMERR_BASE + 1)
      TIMERR_STRUCT equ (TIMERR_BASE + 33)
      TIMECAPS struct @Align
        wPeriodMin UINT ?
        wPeriodMax UINT ?
      TIMECAPS ends
      timecaps_tag typedef TIMECAPS
      PTIMECAPS typedef ptr TIMECAPS
      NPTIMECAPS typedef ptr TIMECAPS
      LPTIMECAPS typedef ptr TIMECAPS
      @DefProto DllImport, timeGetSystemTime, WIN_STD_CALL_CONV,, <:LPMMTIME, :UINT>, 8
    endif
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
      @DefProto DllImport, timeGetTime, WIN_STD_CALL_CONV,, <>, 0
    endif
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
      @DefProto DllImport, timeGetDevCaps, WIN_STD_CALL_CONV,, <:LPTIMECAPS, :UINT>, 8
      @DefProto DllImport, timeBeginPeriod, WIN_STD_CALL_CONV,, <:UINT>, 4
      @DefProto DllImport, timeEndPeriod, WIN_STD_CALL_CONV,, <:UINT>, 4
    endif
  endif
  ;[...]
endif
