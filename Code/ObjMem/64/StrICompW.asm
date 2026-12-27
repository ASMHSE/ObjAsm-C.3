; ==================================================================================================
; Title:      StrICompW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrICompW_SCL, StrICompW_SSE2 and StrICompW_AVX2.
;                 ObjMem.inc selects one of them for the base name StrICompW.
;               - Only the symbol StrICompW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrICompW_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrICompW
; Purpose:    Compare 2 WIDE strings without case sensitivity.
; Arguments:  Arg1: -> WIDE string 1.
;             Arg2: -> WIDE string 2.
; Return:     If string 1 < string 2, then eax < 0.
;             If string 1 = string 2, then eax = 0.
;             If string 1 > string 2, then eax > 0.

OPTION PROC:NONE

.code
align 16
StrICompW proc pString1:PTR, pString2:PTR
  jmp StrICompW_SCL
StrICompW endp

OPTION PROC:DEFAULT

end
