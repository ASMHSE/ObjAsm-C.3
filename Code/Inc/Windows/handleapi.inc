;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\handleapi.h
;             Created on (UTC) 27/11/2026 12:29:19
;             Last modified on (UTC) 11/09/2021 15:27:42

ifndef _APISETHANDLE_
  _APISETHANDLE_ equ <>
  include apiset.inc
  include apisetcconv.inc
  include minwindef.inc
  ;[...]
  INVALID_HANDLE_VALUE equ (- 1)
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, CloseHandle, WIN_STD_CALL_CONV,, <:HANDLE>, 4
    @DefProto DllImport, DuplicateHandle, WIN_STD_CALL_CONV,, <:HANDLE, :HANDLE, :HANDLE, :LPHANDLE, :DWORD, :BOOL, :DWORD>, 28
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
    @DefProto DllImport, CompareObjectHandles, WIN_STD_CALL_CONV,, <:HANDLE, :HANDLE>, 8
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, GetHandleInformation, WIN_STD_CALL_CONV,, <:HANDLE, :LPDWORD>, 8
    @DefProto DllImport, SetHandleInformation, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD, :DWORD>, 12
  endif
  ;[...]
endif
