; ==================================================================================================
; Title:      StrCPosW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrCPosW_SCL, StrCPosW_SSE2 and StrCPosW_AVX2.
;                 ObjMem.inc selects one of them for the base name StrCPosW.
;               - Only the symbol StrCPosW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrCPosW_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCPosW
; Purpose:    Find the first occurrence of string 2 in string 1 with length limitation.
; Arguments:  Arg1: -> WIDE string to look in.
;             Arg2: -> WIDE string to search for.
;             Arg3: Maximal character count of string 1. -1 = no limitation.
; Return:     eax -> Occurrence or NULL if not found or if string 2 is empty.

OPTION PROC:NONE

.code
align 16
StrCPosW proc pString1:PTR, pString2:PTR, dMaxChars:DWORD
  jmp StrCPosW_SCL
StrCPosW endp

OPTION PROC:DEFAULT

end
