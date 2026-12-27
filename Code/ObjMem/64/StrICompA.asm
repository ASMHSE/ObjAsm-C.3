; ==================================================================================================
; Title:      StrICompA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrICompA_SCL, StrICompA_SSE2 and StrICompA_AVX2.
;                 ObjMem.inc selects one of them for the base name StrICompA.
;               - Only the symbol StrICompA is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrICompA_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrICompA
; Purpose:    Compare 2 ANSI strings without case sensitivity.
; Arguments:  Arg1: -> ANSI string 1.
;             Arg2: -> ANSI string 2.
; Return:     If string 1 < string 2, then eax < 0.
;             If string 1 = string 2, then eax = 0.
;             If string 1 > string 2, then eax > 0.

OPTION PROC:NONE

.code
align 16
StrICompA proc pString1:PTR, pString2:PTR
  jmp StrICompA_SCL
StrICompA endp

OPTION PROC:DEFAULT

end
