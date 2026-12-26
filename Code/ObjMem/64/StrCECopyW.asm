; ==================================================================================================
; Title:      StrCECopyW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrCECopyW_SCL, StrCECopyW_SSE2 and StrCECopyW_AVX2.
;                 ObjMem.inc selects one of them for the base name StrCECopyW.
;               - Only the symbol StrCECopyW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrCECopyW_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCECopyW
; Purpose:    Copy a string to a destination buffer with length limitation and return the
;             address of the ZTC.
;             The destination buffer must have enough room for dMaxChars characters + ZTC or, if the
;             source string is shorter, for the source string including the ZTC.
;             Source and destination may overlap.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: -> Source string.
;             Arg3: Maximal number of characters to copy, excluding the ZTC.
; Return:     rax -> ZTC.

OPTION PROC:NONE

.code
align 16
StrCECopyW proc pDstStr:PTR, pSrcStr:PTR, dMaxChars:DWORD
  jmp StrCECopyW_SCL
StrCECopyW endp

OPTION PROC:DEFAULT

end
