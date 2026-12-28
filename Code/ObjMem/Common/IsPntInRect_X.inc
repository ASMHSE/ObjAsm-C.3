; ==================================================================================================
; Title:      IsPntInRect_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  IsPntInRect
; Purpose:    Check if a point is within a rect.
; Arguments:  Arg1: -> POINT.
;             Arg2: -> RECT
; Return:     eax = TRUE or FALSE.

if TARGET_BITNESS eq 32
  $Aux  textequ <ebx>
  $Regs textequ <uses ebx>
else
  $Aux  textequ <r8d>
  $Regs textequ <>
endif

.code
align ALIGN_CODE
%IsPntInRect proc $Regs pPoint:POINTER, pRect:POINTER
  ?mov ecx, pPoint
  ?mov edx, pRect
  mov eax, [xcx].POINT.x
  sub eax, [xdx].RECT.left                              ;eax = x - left
  mov $Aux, [xdx].RECT.right
  sub $Aux, [xdx].RECT.left                             ;$Aux = width
  cmp eax, $Aux                                         ;CF = 1 if 0 <= x - left < width
  jnc @F                                                ;x isn't in the RECT => don't check y

  mov eax, [xcx].POINT.y
  sub eax, [xdx].RECT.top                               ;eax = y - top
  mov $Aux, [xdx].RECT.bottom
  sub $Aux, [xdx].RECT.top                              ;$Aux = height
  cmp eax, $Aux                                         ;CF = 1 if 0 <= y - top < height
@@:
  sbb eax, eax
  neg eax                                               ;eax = TRUE if CF was set
  ret
IsPntInRect endp
