;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\utilapiset.h
;             Created on (UTC) 27/11/2026 12:29:32
;             Last modified on (UTC) 11/09/2021 15:27:42

ifndef _APISETUTIL_
  _APISETUTIL_ equ <>
  include apiset.inc
  include apisetcconv.inc
  include minwindef.inc
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, EncodePointer, WIN_STD_CALL_CONV,, <:PVOID>, 4
    @DefProto DllImport, DecodePointer, WIN_STD_CALL_CONV,, <:PVOID>, 4
    @DefProto DllImport, EncodeSystemPointer, WIN_STD_CALL_CONV,, <:PVOID>, 4
    @DefProto DllImport, DecodeSystemPointer, WIN_STD_CALL_CONV,, <:PVOID>, 4
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
    @DefProto DllImport, EncodeRemotePointer, WIN_STD_CALL_CONV,, <:HANDLE, :PVOID, :ptr PVOID>, 12
    @DefProto DllImport, DecodeRemotePointer, WIN_STD_CALL_CONV,, <:HANDLE, :PVOID, :ptr PVOID>, 12
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_PC_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, Beep, WIN_STD_CALL_CONV,, <:DWORD, :DWORD>, 8
  endif
  ;[...]
endif
