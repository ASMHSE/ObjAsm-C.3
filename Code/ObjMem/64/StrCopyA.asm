; ==================================================================================================
; Title:      StrCopyA.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, July 2022
;               - Return value added.
;             Version C.1.2, December 2026
;               - Replaced by StrCopyA_SCL, StrCopyA_SSE2 and StrCopyA_AVX. ObjMem.inc selects
;                 one of them for the base name StrCopyA.
;               - Only the symbol StrCopyA is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrCopyA_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCopyA
; Purpose:    Copy an ANSI string to a destination buffer. Source and destination may overlap.
; Arguments:  Arg1: -> Destination ANSI string buffer.
;             Arg2: -> Source ANSI string.
; Return:     eax = Number of BYTEs copied, including the ZTC.

OPTION PROC:NONE

.code
align 16
StrCopyA proc pDstStr:PTR, pSrcStr:PTR
  jmp StrCopyA_SCL
StrCopyA endp

OPTION PROC:DEFAULT

end
