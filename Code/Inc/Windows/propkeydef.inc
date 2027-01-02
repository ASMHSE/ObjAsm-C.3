;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\propkeydef.h
;             Created on (UTC) 27/11/2026 12:29:27
;             Last modified on (UTC) 21/06/2021 16:00:30

ifndef PID_FIRST_USABLE
  ifndef PID_FIRST_USABLE
  PID_FIRST_USABLE equ 2
  endif
endif
ifndef REFPROPERTYKEY
  ;[...]
  REFPROPERTYKEY typedef ptr PROPERTYKEY
endif
ifdef DEFINE_PROPERTYKEY
endif
ifdef INITGUID
  ifndef DEFINE_PROPERTYKEY
  DEFINE_PROPERTYKEY macro name_, l, w1, w2, b1, b2, b3, b4, b5, b6, b7, b8, pid
    .err <DEFINE_PROPERTYKEY: C code, not translated>
    exitm <0>
  endm
  endif
else
  ifndef DEFINE_PROPERTYKEY
  DEFINE_PROPERTYKEY macro name_, l, w1, w2, b1, b2, b3, b4, b5, b6, b7, b8, pid
    .err <DEFINE_PROPERTYKEY: C code, not translated>
    exitm <0>
  endm
  endif
endif
ifndef IsEqualPropertyKey
  IsEqualPropertyKey macro a, b
    exitm <(((a).pid eq (b).pid) and IsEqualIID((a).fmtid, (b).fmtid))>
  endm
endif
ifndef _PROPERTYKEY_EQUALITY_OPERATORS_
  _PROPERTYKEY_EQUALITY_OPERATORS_ equ <>
  ;[...]
endif
