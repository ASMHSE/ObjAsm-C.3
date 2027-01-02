;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\heapapi.h
;             Created on (UTC) 27/11/2026 12:29:19
;             Last modified on (UTC) 11/09/2021 15:27:42

ifndef _HEAPAPI_H_
  _HEAPAPI_H_ equ <>
  include apiset.inc
  include apisetcconv.inc
  include minwindef.inc
  include minwinbase.inc
  ;[...]
  DECLSPEC_ALLOCATOR equ <__declspec(allocator)>
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    HEAP_SUMMARY struct
      cb DWORD ?
      cbAllocated SIZE_T ?
      cbCommitted SIZE_T ?
      cbReserved SIZE_T ?
      cbMaxReserve SIZE_T ?
    HEAP_SUMMARY ends
    _HEAP_SUMMARY typedef HEAP_SUMMARY
    PHEAP_SUMMARY typedef ptr HEAP_SUMMARY
    LPHEAP_SUMMARY typedef PHEAP_SUMMARY
    @DefProto DllImport, HeapCreate, WIN_STD_CALL_CONV,, <:DWORD, :SIZE_T, :SIZE_T>, 12
    @DefProto DllImport, HeapDestroy, WIN_STD_CALL_CONV,, <:HANDLE>, 4
    @DefProto DllImport, HeapAlloc, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD, :SIZE_T>, 12
    @DefProto DllImport, HeapReAlloc, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD, :LPVOID, :SIZE_T>, 16
    @DefProto DllImport, HeapFree, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD, :LPVOID>, 12
    @DefProto DllImport, HeapSize, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD, :LPCVOID>, 12
    @DefProto DllImport, GetProcessHeap, WIN_STD_CALL_CONV,, <>, 0
    @DefProto DllImport, HeapCompact, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD>, 8
    @DefProto DllImport, HeapSetInformation, WIN_STD_CALL_CONV,, <:HANDLE, :HEAP_INFORMATION_CLASS, :PVOID, :SIZE_T>, 16
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, HeapValidate, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD, :LPCVOID>, 12
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP)
    HeapSummary proto WIN_STD_CALL_CONV :HANDLE, :DWORD, :LPHEAP_SUMMARY
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, GetProcessHeaps, WIN_STD_CALL_CONV,, <:DWORD, :PHANDLE>, 8
    @DefProto DllImport, HeapLock, WIN_STD_CALL_CONV,, <:HANDLE>, 4
    @DefProto DllImport, HeapUnlock, WIN_STD_CALL_CONV,, <:HANDLE>, 4
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, HeapWalk, WIN_STD_CALL_CONV,, <:HANDLE, :LPPROCESS_HEAP_ENTRY>, 8
    @DefProto DllImport, HeapQueryInformation, WIN_STD_CALL_CONV,, <:HANDLE, :HEAP_INFORMATION_CLASS, :PVOID, :SIZE_T, :PSIZE_T>, 20
  endif
  ;[...]
endif
