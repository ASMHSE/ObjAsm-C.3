; ==================================================================================================
; Title:      BStrReplaceWithCopy.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2024
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by BStrReplaceWithCopy_SCL,
;                 BStrReplaceWithCopy_SSE2 and BStrReplaceWithCopy_AVX.
;                 ObjMem.inc selects one of them for BStrReplaceWithCopy.
;               - Only the symbol BStrReplaceWithCopy is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

BStrReplaceWithCopy_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrReplaceWithCopy
; Purpose:    Dispose a BSTR and replace it with a copy of another BSTR.
; Arguments:  Arg1: -> BSTR to be replaced.
;             Arg2: -> Replacing source BSTR.
; Return:     eax -> Replacing BSTR copy or NULL if failed.

OPTION PROC:NONE

.code
align 16
BStrReplaceWithCopy proc p1:PTR, p2:PTR
  jmp BStrReplaceWithCopy_SCL
BStrReplaceWithCopy endp

OPTION PROC:DEFAULT

end
