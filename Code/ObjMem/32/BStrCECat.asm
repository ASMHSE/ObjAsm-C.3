; ==================================================================================================
; Title:      BStrCECat.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrCECat_X.inc.
;             Version C.1.2, December 2026
;               - Replaced by BStrCECat_SCL, BStrCECat_SSE2 and BStrCECat_AVX.
;                 ObjMem.inc selects one of them for BStrCECat.
;               - Only the symbol BStrCECat is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

BStrCECat_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCECat
; Purpose:    Concatenate 2 BSTRs with length limitation and return the ending zero character
;             address. The destination string buffer should have at least enough room for the
;             maximum number of characters + 1.
; Arguments:  Arg1: -> Destination BSTR.
;             Arg2: -> Source BSTR.
;             Arg3: Maximal number of characters the destination string can hold excluding the ZTC.
; Return:     eax -> ZTC.

OPTION PROC:NONE

.code
align 16
BStrCECat proc p1:PTR, p2:PTR, p3:DWORD
  jmp BStrCECat_SCL
BStrCECat endp

OPTION PROC:DEFAULT

end
