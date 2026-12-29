; ==================================================================================================
; Title:      PowerOf10Macros_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Macro of St0ToStr and StrToSt0.
; ==================================================================================================


externdef PowerOf10Table:XMMWORD
externdef PowerOf10Table2:XMMWORD

; --------------------------------------------------------------------------------------------------
; Macro:      ScaleByPowerOf10
; Purpose:    Multiply st(0) with a power of 10. It is more accurate than the exponential function,
;             because each multiplication has an error of only half a unit in the last place.
; Arguments:  eax = exponent [-8191..8191].
; Return:     st(0) = result. eax, xcx and xdx are changed.

ScaleByPowerOf10 macro
  local Positive, NextUp, NextDown, SkipUp, SkipDown, Done
  lea xdx, PowerOf10Table
  mov ecx, eax
  test eax, eax
  jns Positive
  neg ecx
  mov eax, ecx
  and eax, 15
  shl eax, 4
  fld REAL10 ptr [xdx + xax]
  fdivp st(1), st(0)
  lea xdx, PowerOf10Table2
  shr ecx, 4
  jz Done
NextDown:
  shr ecx, 1
  jnc SkipDown
  fld REAL10 ptr [xdx]
  fdivp st(1), st(0)
SkipDown:
  lea xdx, [xdx + 16]
  test ecx, ecx
  jnz NextDown
  jmp Done
Positive:
  and eax, 15
  shl eax, 4
  fld REAL10 ptr [xdx + xax]
  fmulp st(1), st(0)
  lea xdx, PowerOf10Table2
  shr ecx, 4
  jz Done
NextUp:
  shr ecx, 1
  jnc SkipUp
  fld REAL10 ptr [xdx]
  fmulp st(1), st(0)
SkipUp:
  lea xdx, [xdx + 16]
  test ecx, ecx
  jnz NextUp
Done:
endm
