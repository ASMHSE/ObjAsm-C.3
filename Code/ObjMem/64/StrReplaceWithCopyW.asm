; ==================================================================================================
; Title:      StrReplaceWithCopyW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrReplaceWithCopyW_SCL,
;                 StrReplaceWithCopyW_SSE2 and StrReplaceWithCopyW_AVX.
;                 ObjMem.inc selects one of them for StrReplaceWithCopyW.
;               - Only the symbol StrReplaceWithCopyW is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrReplaceWithCopyW_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrReplaceWithCopyW
; Purpose:    Dispose a WIDE string and replace it with a a copy of another WIDE string.
; Arguments:  Arg1: -> -> WIDE String to be replaced.
;             Arg2: -> Replacing source WIDE string.
; Return:     rax -> Replacing WIDE string copy or NULL if failed.

OPTION PROC:NONE

.code
align 16
StrReplaceWithCopyW proc p1:PTR, p2:PTR
  jmp StrReplaceWithCopyW_SCL
StrReplaceWithCopyW endp

OPTION PROC:DEFAULT

end
