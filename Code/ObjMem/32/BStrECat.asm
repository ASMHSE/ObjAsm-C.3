; ==================================================================================================
; Title:      BStrECat.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrECat_X.inc.
;             Version C.1.2, December 2026
;               - Replaced by BStrECat_SCL, BStrECat_SSE2 and BStrECat_AVX.
;                 ObjMem.inc selects one of them for BStrECat.
;               - Only the symbol BStrECat is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

BStrECat_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrECat
; Purpose:    Append a BSTR to another and return the address of the ending zero character.
;             BStrECat does not perform any length checking. The destination buffer must have room
;             for at least BStrLength(Destination) + BStrLength(Source) + 1 characters.
; Arguments:  Arg1: -> Destination BSTR.
;             Arg2: -> Source BSTR.
; Return:     eax -> ZTC.

OPTION PROC:NONE

.code
align 16
BStrECat proc p1:PTR, p2:PTR
  jmp BStrECat_SCL
BStrECat endp

OPTION PROC:DEFAULT

end
