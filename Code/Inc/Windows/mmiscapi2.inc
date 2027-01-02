;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 18:28:22
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\mmiscapi2.h
;             Created on (UTC) 27/11/2026 12:29:23
;             Last modified on (UTC) 11/09/2021 15:27:52

ifndef _MMISCAPI2_H_
  _MMISCAPI2_H_ equ <>
  include apiset.inc
  include apisetcconv.inc
  include mmsyscom.inc
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    TYPE_TIMECALLBACK typedef proto WIN_STD_CALL_CONV :UINT, :UINT, :DWORD_PTR, :DWORD_PTR, :DWORD_PTR
    TIMECALLBACK typedef ptr TYPE_TIMECALLBACK

    LPTIMECALLBACK typedef ptr TIMECALLBACK
    TIME_ONESHOT equ 0000h
    TIME_PERIODIC equ 0001h
    TIME_CALLBACK_FUNCTION equ 0000h
    TIME_CALLBACK_EVENT_SET equ 0010h
    TIME_CALLBACK_EVENT_PULSE equ 0020h
    if WINVER ge 0501h
      TIME_KILL_SYNCHRONOUS equ 0100h
    endif
    @DefProto DllImport, timeSetEvent, WIN_STD_CALL_CONV,, <:UINT, :UINT, :LPTIMECALLBACK, :DWORD_PTR, :UINT>, 20
    @DefProto DllImport, timeKillEvent, WIN_STD_CALL_CONV,, <:UINT>, 4
  endif
  ;[...]
endif
