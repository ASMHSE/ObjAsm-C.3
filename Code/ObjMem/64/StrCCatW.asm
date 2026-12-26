; ==================================================================================================
; Title:      StrCCatW.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, July 2022
;               - Return value added.
;             Version C.1.2, December 2026
;               - Replaced by StrCCatW_SCL, StrCCatW_SSE2 and StrCCatW_AVX2.
;                 ObjMem.inc selects one of them for the base name StrCCatW.
;               - Only the symbol StrCCatW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrCCatW_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCCatW
; Purpose:    Append a string to another with length limitation.
;             The destination buffer must have enough room for dMaxChars characters + ZTC.
;             Nothing is changed if the destination string already has dMaxChars or more characters.
; Arguments:  Arg1: -> Destination string.
;             Arg2: -> Source string.
;             Arg3: Maximal number of characters of the destination string, excluding the ZTC.
; Return:     eax = Number of added BYTEs.

OPTION PROC:NONE

.code
align 16
StrCCatW proc pDstStr:PTR, pSrcStr:PTR, dMaxChars:DWORD
  jmp StrCCatW_SCL
StrCCatW endp

OPTION PROC:DEFAULT

end
