; ==================================================================================================
; Title:      StrReplaceWithCopyA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrReplaceWithCopyA_SCL,
;                 StrReplaceWithCopyA_SSE2 and StrReplaceWithCopyA_AVX.
;                 ObjMem.inc selects one of them for StrReplaceWithCopyA.
;               - Only the symbol StrReplaceWithCopyA is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrReplaceWithCopyA_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrReplaceWithCopyA
; Purpose:    Dispose an ANSI string and replace it with a a copy of another ANSI string.
; Arguments:  Arg1: -> -> ANSI String to be replaced.
;             Arg2: -> Replacing source ANSI string.
; Return:     rax -> Replacing ANSI string copy or NULL if failed.

OPTION PROC:NONE

.code
align 16
StrReplaceWithCopyA proc p1:PTR, p2:PTR
  jmp StrReplaceWithCopyA_SCL
StrReplaceWithCopyA endp

OPTION PROC:DEFAULT

end
