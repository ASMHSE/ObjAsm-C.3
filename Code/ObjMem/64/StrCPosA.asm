; ==================================================================================================
; Title:      StrCPosA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrCPosA_SCL, StrCPosA_SSE2 and StrCPosA_AVX2.
;                 ObjMem.inc selects one of them for the base name StrCPosA.
;               - Only the symbol StrCPosA is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrCPosA_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCPosA
; Purpose:    Find the first occurrence of string 2 in string 1 with length limitation.
; Arguments:  Arg1: -> ANSI string to look in.
;             Arg2: -> ANSI string to search for.
;             Arg3: Maximal character count of string 1. -1 = no limitation.
; Return:     rax -> Occurrence or NULL if not found or if string 2 is empty.

OPTION PROC:NONE

.code
align 16
StrCPosA proc pString1:PTR, pString2:PTR, dMaxChars:DWORD
  jmp StrCPosA_SCL
StrCPosA endp

OPTION PROC:DEFAULT

end
