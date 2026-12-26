; ==================================================================================================
; Title:      StrCopyW.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, July 2022
;               - Return value added.
;             Version C.1.2, December 2026
;               - Replaced by StrCopyW_SCL, StrCopyW_SSE2 and StrCopyW_AVX. ObjMem.inc selects
;                 one of them for the base name StrCopyW.
;               - Only the symbol StrCopyW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrCopyW_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCopyW
; Purpose:    Copy a WIDE string to a destination buffer. Source and destination may overlap.
; Arguments:  Arg1: -> Destination WIDE string buffer.
;             Arg2: -> Source WIDE string.
; Return:     eax = Number of BYTEs copied, including the ZTC.

OPTION PROC:NONE

.code
align 16
StrCopyW proc pDstStr:PTR, pSrcStr:PTR
  jmp StrCopyW_SCL
StrCopyW endp

OPTION PROC:DEFAULT

end
