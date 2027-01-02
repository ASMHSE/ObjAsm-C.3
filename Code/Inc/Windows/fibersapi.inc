;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\fibersapi.h
;             Created on (UTC) 27/11/2026 12:29:18
;             Last modified on (UTC) 11/09/2021 15:27:42

ifndef _FIBERS_H_
  _FIBERS_H_ equ <>
  include apiset.inc
  include apisetcconv.inc
  include minwindef.inc
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    if (_WIN32_WINNT ge 0600h)
      ifndef FLS_OUT_OF_INDEXES
        FLS_OUT_OF_INDEXES equ (0FFFFFFFFh)
      endif
      @DefProto DllImport, FlsAlloc, WIN_STD_CALL_CONV,, <:PFLS_CALLBACK_FUNCTION>, 4
      @DefProto DllImport, FlsGetValue, WIN_STD_CALL_CONV,, <:DWORD>, 4
      @DefProto DllImport, FlsSetValue, WIN_STD_CALL_CONV,, <:DWORD, :PVOID>, 8
      @DefProto DllImport, FlsFree, WIN_STD_CALL_CONV,, <:DWORD>, 4
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    if (_WIN32_WINNT ge 0600h)
      @DefProto DllImport, IsThreadAFiber, WIN_STD_CALL_CONV,, <>, 0
    endif
  endif
  ;[...]
endif
