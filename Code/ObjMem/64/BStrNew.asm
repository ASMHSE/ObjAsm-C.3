; ==================================================================================================
; Title:      BStrNew.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrNew_X.inc.
;               - 32 bit: no longer allocates twice the needed memory.
;             Version C.1.2, December 2026
;               - Replaced by BStrNew_SCL, BStrNew_SSE2 and BStrNew_AVX.
;                 ObjMem.inc selects one of them for BStrNew.
;               - Only the symbol BStrNew is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

BStrNew_SCL proto :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrNew
; Purpose:    Allocate an new copy of the source BSTR.
;             If the pointer to the source string is NULL, BStrNew returns NULL and doesn't
;             allocate any heap space. Otherwise, BStrNew makes a duplicate of the source string
;             (an empty source BSTR results in a new empty BSTR).
;             The allocated space is Length(String) + 1 character.
; Arguments:  Arg1: -> Source BSTR.
; Return:     rax -> New BSTR copy or NULL.

OPTION PROC:NONE

.code
align 16
BStrNew proc p1:PTR
  jmp BStrNew_SCL
BStrNew endp

OPTION PROC:DEFAULT

end
