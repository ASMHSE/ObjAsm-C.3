;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\threadpoollegacyapiset.h
;             Created on (UTC) 27/11/2026 12:29:31
;             Last modified on (UTC) 11/09/2021 15:27:42

ifndef _THREADPOOLLEGACYAPISET_H_
  _THREADPOOLLEGACYAPISET_H_ equ <>
  include apiset.inc
  include apisetcconv.inc
  include minwindef.inc
  include minwinbase.inc
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, QueueUserWorkItem, WIN_STD_CALL_CONV,, <:LPTHREAD_START_ROUTINE, :PVOID, :ULONG>, 12
    @DefProto DllImport, UnregisterWaitEx, WIN_STD_CALL_CONV,, <:HANDLE, :HANDLE>, 8
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, CreateTimerQueue, WIN_STD_CALL_CONV,, <>, 0
    @DefProto DllImport, CreateTimerQueueTimer, WIN_STD_CALL_CONV,, <:PHANDLE, :HANDLE, :WAITORTIMERCALLBACK, :PVOID, :DWORD, :DWORD, :ULONG>, 28
    @DefProto DllImport, ChangeTimerQueueTimer, WIN_STD_CALL_CONV,, <:HANDLE, :HANDLE, :ULONG, :ULONG>, 16
    @DefProto DllImport, DeleteTimerQueueTimer, WIN_STD_CALL_CONV,, <:HANDLE, :HANDLE, :HANDLE>, 12
    @DefProto DllImport, DeleteTimerQueue, WIN_STD_CALL_CONV,, <:HANDLE>, 4
    @DefProto DllImport, DeleteTimerQueueEx, WIN_STD_CALL_CONV,, <:HANDLE, :HANDLE>, 8
  endif
  ;[...]
endif
