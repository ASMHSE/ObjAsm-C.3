;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 15:37:33
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\wincon.h
;             Created on (UTC) 11/09/2021 17:27:42
;             Last modified on (UTC) 11/09/2021 17:27:42

include winapifamily.inc
ifndef _WINCON_
  _WINCON_ equ <>
  ;[...]
  include wincontypes.inc
  ifndef NOGDI
    include wingdi.inc
  endif
  ifndef NOAPISET
    include consoleapi.inc
    include consoleapi2.inc
    include consoleapi3.inc
  endif
  CONSOLE_REAL_OUTPUT_HANDLE equ ((- 2))
  CONSOLE_REAL_INPUT_HANDLE equ ((- 3))
  CONSOLE_TEXTMODE_BUFFER equ 1
  if (_WIN32_WINNT ge 0500h)
  endif
  ;[...]
endif
