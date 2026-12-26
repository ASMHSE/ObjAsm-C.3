; ==================================================================================================
; Title:      StrCCopyW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrCCopyW_SCL, StrCCopyW_SSE2 and StrCCopyW_AVX2.
;                 ObjMem.inc selects one of them for the base name StrCCopyW.
;               - Only the symbol StrCCopyW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrCCopyW_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCCopyW
; Purpose:    Copy a string to a destination buffer with length limitation.
;             The destination buffer must have enough room for dMaxChars characters + ZTC or, if the
;             source string is shorter, for the source string including the ZTC.
;             Source and destination may overlap.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: -> Source string.
;             Arg3: Maximal number of characters to copy, excluding the ZTC.
; Return:     eax = Number of copied BYTEs, including the ZTC.

OPTION PROC:NONE

.code
align 16
StrCCopyW proc pDstStr:PTR, pSrcStr:PTR, dMaxChars:DWORD
  jmp StrCCopyW_SCL
StrCCopyW endp

OPTION PROC:DEFAULT

end
