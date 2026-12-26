; ==================================================================================================
; Title:      StrCECopyA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrCECopyA_SCL, StrCECopyA_SSE2 and StrCECopyA_AVX2.
;                 ObjMem.inc selects one of them for the base name StrCECopyA.
;               - Only the symbol StrCECopyA is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrCECopyA_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCECopyA
; Purpose:    Copy a string to a destination buffer with length limitation and return the
;             address of the ZTC.
;             The destination buffer must have enough room for dMaxChars characters + ZTC or, if the
;             source string is shorter, for the source string including the ZTC.
;             Source and destination may overlap.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: -> Source string.
;             Arg3: Maximal number of characters to copy, excluding the ZTC.
; Return:     eax -> ZTC.

OPTION PROC:NONE

.code
align 16
StrCECopyA proc pDstStr:PTR, pSrcStr:PTR, dMaxChars:DWORD
  jmp StrCECopyA_SCL
StrCECopyA endp

OPTION PROC:DEFAULT

end
