;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\apiquery2.h
;             Created on (UTC) 27/11/2026 12:29:11
;             Last modified on (UTC) 11/09/2021 15:27:52

ifndef _APIQUERY2_H_
  _APIQUERY2_H_ equ <>
  include apiset.inc
  include apisetcconv.inc
  include minwindef.inc
  ifdef API_QUERY_IMPORT
    APICONTRACT equ <DECLSPEC_IMPORT>
  else
    ifndef APICONTRACT
    APICONTRACT equ <>
    endif
  endif
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    @DefProto DllImport, IsApiSetImplemented, WIN_STD_CALL_CONV,, <:PCSTR>, 4
  endif
  ;[...]
endif
