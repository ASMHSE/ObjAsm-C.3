;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\interlockedapi.h
;             Created on (UTC) 27/11/2026 12:29:21
;             Last modified on (UTC) 11/09/2021 15:27:42

ifndef _INTERLOCKAPI_H_
  _INTERLOCKAPI_H_ equ <>
  include apiset.inc
  include apisetcconv.inc
  include minwindef.inc
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
    ifndef NOWINBASEINTERLOCK
      ifndef _NTOS_
      endif
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    ifndef NOWINBASEINTERLOCK
      ifndef _NTOS_
        if Defined(_SLIST_HEADER_) and  not Defined(_NTOSP_)
          @DefProto DllImport, InitializeSListHead, WIN_STD_CALL_CONV,, <:PSLIST_HEADER>, 4
          @DefProto DllImport, InterlockedPopEntrySList, WIN_STD_CALL_CONV,, <:PSLIST_HEADER>, 4
          @DefProto DllImport, InterlockedPushEntrySList, WIN_STD_CALL_CONV,, <:PSLIST_HEADER, :PSLIST_ENTRY>, 8
          if (NTDDI_VERSION ge NTDDI_WIN8)
            InterlockedPushListSList equ <InterlockedPushListSListEx>
            @DefProto DllImport, InterlockedPushListSListEx, WIN_STD_CALL_CONV,, <:PSLIST_HEADER, :PSLIST_ENTRY, :PSLIST_ENTRY, :ULONG>, 16
          endif
          @DefProto DllImport, InterlockedFlushSList, WIN_STD_CALL_CONV,, <:PSLIST_HEADER>, 4
          @DefProto DllImport, QueryDepthSList, WIN_STD_CALL_CONV,, <:PSLIST_HEADER>, 4
        endif
      endif
    endif
  endif
  ;[...]
endif
