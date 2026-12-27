; ==================================================================================================
; Title:      CenterForm_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  CenterForm
; Purpose:    Calculate the starting coordinate of a window based on the screen and the window size.
; Arguments:  Arg1: Window size in pixel.
;             Arg2: Screen size in pixel.
; Return:     eax = Starting point in pixel, 0 if the window is larger than the screen.

OPTION PROC:NONE

.code
align ALIGN_CODE
CenterForm proc dWindowSize:DWORD, dScreenSize:DWORD
if TARGET_BITNESS eq 32
  mov eax, [esp + 8]                                    ;Screen size
  sub eax, [esp + 4]                                    ;Window size
else
  mov eax, edx                                          ;Screen size
  sub eax, ecx                                          ;Window size
endif
  jns @F                                                ;Window fits on the screen
  xor eax, eax                                          ;Larger than the screen => 0
@@:
  shr eax, 1
if TARGET_BITNESS eq 32
  ret 8
else
  ret
endif
CenterForm endp

OPTION PROC:DEFAULT
