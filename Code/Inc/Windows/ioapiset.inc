;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 18:28:22
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\ioapiset.h
;             Created on (UTC) 27/11/2026 12:29:21
;             Last modified on (UTC) 11/09/2021 15:27:42

ifndef _IO_APISET_H_
  _IO_APISET_H_ equ <>
  include apiset.inc
  include apisetcconv.inc
  include minwindef.inc
  include minwinbase.inc
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, CreateIoCompletionPort, WIN_STD_CALL_CONV,, <:HANDLE, :HANDLE, :ULONG_PTR, :DWORD>, 16
    @DefProto DllImport, GetQueuedCompletionStatus, WIN_STD_CALL_CONV,, <:HANDLE, :LPDWORD, :PULONG_PTR, :ptr LPOVERLAPPED, :DWORD>, 20
    if (_WIN32_WINNT ge 0600h)
      @DefProto DllImport, GetQueuedCompletionStatusEx, WIN_STD_CALL_CONV,, <:HANDLE, :LPOVERLAPPED_ENTRY, :ULONG, :PULONG, :DWORD, :BOOL>, 24
    endif
    @DefProto DllImport, PostQueuedCompletionStatus, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD, :ULONG_PTR, :LPOVERLAPPED>, 16
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_APP or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, DeviceIoControl, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD, :LPVOID, :DWORD, :LPVOID, :DWORD, :LPDWORD, :LPOVERLAPPED>, 32
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, GetOverlappedResult, WIN_STD_CALL_CONV,, <:HANDLE, :LPOVERLAPPED, :LPDWORD, :BOOL>, 16
    if (_WIN32_WINNT ge 0600h)
      @DefProto DllImport, CancelIoEx, WIN_STD_CALL_CONV,, <:HANDLE, :LPOVERLAPPED>, 8
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, CancelIo, WIN_STD_CALL_CONV,, <:HANDLE>, 4
    @DefProto DllImport, GetOverlappedResultEx, WIN_STD_CALL_CONV,, <:HANDLE, :LPOVERLAPPED, :LPDWORD, :DWORD, :BOOL>, 20
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    if (_WIN32_WINNT ge 0600h)
      @DefProto DllImport, CancelSynchronousIo, WIN_STD_CALL_CONV,, <:HANDLE>, 4
    endif
  endif
  ;[...]
endif
