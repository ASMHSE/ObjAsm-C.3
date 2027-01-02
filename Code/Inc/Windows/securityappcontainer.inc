;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\securityappcontainer.h
;             Created on (UTC) 27/11/2026 12:29:29
;             Last modified on (UTC) 11/09/2021 15:27:52

ifndef _APIAPPCONTAINER_
  _APIAPPCONTAINER_ equ <>
  include apiset.inc
  include apisetcconv.inc
  include minwindef.inc
  include minwinbase.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    ;[...]
    if NTDDI_VERSION ge NTDDI_WIN8
      GetAppContainerNamedObjectPath proto WIN_STD_CALL_CONV :HANDLE, :PSID, :ULONG, :LPWSTR, :PULONG
    endif
    ;[...]
  endif
endif
