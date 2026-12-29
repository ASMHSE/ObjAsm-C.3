; ==================================================================================================
; Title:      BStrCat.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrCat_X.inc.
;             Version C.1.2, December 2026
;               - Replaced by BStrCat_SCL, BStrCat_SSE2 and BStrCat_AVX.
;                 ObjMem.inc selects one of them for BStrCat.
;               - Only the symbol BStrCat is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

BStrCat_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCat
; Purpose:    Concatenate 2 BSTRs.
; Arguments:  Arg1: Destination BSTR.
;             Arg2: Source BSTR.
; Return:     Nothing.

OPTION PROC:NONE

.code
align 16
BStrCat proc p1:PTR, p2:PTR
  jmp BStrCat_SCL
BStrCat endp

OPTION PROC:DEFAULT

end
