; ==================================================================================================
; Title:      BStrCCat.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, July 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrCCat_X.inc.
;             Version C.1.2, December 2026
;               - Replaced by BStrCCat_SCL, BStrCCat_SSE2 and BStrCCat_AVX.
;                 ObjMem.inc selects one of them for BStrCCat.
;               - Only the symbol BStrCCat is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

BStrCCat_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCCat
; Purpose:    Concatenate 2 BSTRs with length limitation.
;             The destination string buffer should have at least enough room for the maximum number
;             of characters + 1.
; Arguments:  Arg1: -> Destination BSTR.
;             Arg2: -> Source BSTR.
;             Arg3: Maximal number of characters the destination string can hold excluding the ZTC.
; Return:     Nothing.

OPTION PROC:NONE

.code
align 16
BStrCCat proc p1:PTR, p2:PTR, p3:DWORD
  jmp BStrCCat_SCL
BStrCCat endp

OPTION PROC:DEFAULT

end
