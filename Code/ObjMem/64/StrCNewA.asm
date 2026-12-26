; ==================================================================================================
; Title:      StrCNewA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrCNewA_SCL, StrCNewA_SSE2 and StrCNewA_AVX2.
;                 ObjMem.inc selects one of them for the base name StrCNewA.
;               - Only the symbol StrCNewA is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrCNewA_SCL proto :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCNewA
; Purpose:    Allocate a new copy of the source string with length limitation.
;             If the pointer to the source string is NULL, StrCNew returns NULL and doesn't allocate
;             any memory space. The allocated memory space is the limited length + ZTC.
; Arguments:  Arg1: -> Source string.
;             Arg2: Maximal character count.
; Return:     rax -> New string copy or NULL if failed.

OPTION PROC:NONE

.code
align 16
StrCNewA proc pString:PTR, dMaxChars:DWORD
  jmp StrCNewA_SCL
StrCNewA endp

OPTION PROC:DEFAULT

end
