; ==================================================================================================
; Title:      StrCECatW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrCECatW_SCL, StrCECatW_SSE2 and StrCECatW_AVX2.
;                 ObjMem.inc selects one of them for the base name StrCECatW.
;               - Only the symbol StrCECatW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrCECatW_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCECatW
; Purpose:    Append a string to another with length limitation and return the address of the ZTC.
;             The destination buffer must have enough room for dMaxChars characters + ZTC.
;             Nothing is changed if the destination string already has dMaxChars or more characters.
; Arguments:  Arg1: -> Destination string.
;             Arg2: -> Source string.
;             Arg3: Maximal number of characters of the destination string, excluding the ZTC.
; Return:     eax -> ZTC.

OPTION PROC:NONE

.code
align 16
StrCECatW proc pDstStr:PTR, pSrcStr:PTR, dMaxChars:DWORD
  jmp StrCECatW_SCL
StrCECatW endp

OPTION PROC:DEFAULT

end
