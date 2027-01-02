;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\mmsystem.h
;             Created on (UTC) 27/11/2026 12:29:23
;             Last modified on (UTC) 11/09/2021 15:27:36

include winapifamily.inc
ifndef _INC_MMSYSTEM
  _INC_MMSYSTEM equ <>
  include mmsyscom.inc
  @PackPush 1
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    ifndef MMNOMCI
      include mciapi.inc
    endif
    include mmiscapi.inc
    include mmiscapi2.inc
    include playsoundapi.inc
    include mmeapi.inc
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    ifndef MMNOTIMER
      include timeapi.inc
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    include joystickapi.inc
    ifndef NEWTRANSPARENT
      NEWTRANSPARENT equ 3
      QUERYROPSUPPORT equ 40
    endif
    SELECTDIB equ 41
    DIBINDEX macro n
      exitm <MAKELONG((n), 10FFh)>
    endm
    ifndef SC_SCREENSAVE
      ifndef SC_SCREENSAVE
      SC_SCREENSAVE equ 0F140h
      endif
    endif
  endif
  ;[...]
  @PackPop
endif
