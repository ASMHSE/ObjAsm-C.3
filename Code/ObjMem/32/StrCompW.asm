; ==================================================================================================
; Title:      StrCompW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrCompW_SCL, StrCompW_SSE2 and StrCompW_AVX2.
;                 ObjMem.inc selects one of them for the base name StrCompW.
;               - Only the symbol StrCompW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrCompW_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCompW
; Purpose:    Compare 2 WIDE strings with case sensitivity.
; Arguments:  Arg1: -> WIDE string 1.
;             Arg2: -> WIDE string 2.
; Return:     If string 1 < string 2, then eax < 0.
;             If string 1 = string 2, then eax = 0.
;             If string 1 > string 2, then eax > 0.

OPTION PROC:NONE

.code
align 16
StrCompW proc pString1:PTR, pString2:PTR
  jmp StrCompW_SCL
StrCompW endp

OPTION PROC:DEFAULT

end
