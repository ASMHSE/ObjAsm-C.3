; ==================================================================================================
; Title:      BStrComp.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2024.
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by BStrComp_SCL, BStrComp_SSE2 and BStrComp_AVX2.
;                 ObjMem.inc selects one of them for the base name BStrComp.
;               - Only the symbol BStrComp is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

BStrComp_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrComp
; Purpose:    Compare 2 BSTRs.
; Arguments:  Arg1: First BSTR.
;             Arg2: Second BSTR.
; Return:     eax = 0 if both BSTRs are identical, otherwise non zero.

OPTION PROC:NONE

.code
align 16
BStrComp proc bstr1:PTR, bstr2:PTR
  jmp BStrComp_SCL
BStrComp endp

OPTION PROC:DEFAULT

end
