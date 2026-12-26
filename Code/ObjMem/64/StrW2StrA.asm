; ==================================================================================================
; Title:      StrW2StrA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrW2StrA_SCL, StrW2StrA_SSE2 and StrW2StrA_AVX2. ObjMem.inc selects
;                 one of them for the base name StrW2StrA.
;               - If a character is greater than 0FFh, the destination gets a ZTC.
;               - Only the symbol StrW2StrA is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrW2StrA_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrW2StrA
; Purpose:    Convert a WIDE string into an ANSI string. The high BYTE of each character is removed,
;             no code page is used.
; Arguments:  Arg1: -> Destination ANSI string buffer.
;             Arg2: -> Source WIDE string.
; Return:     eax = Number of characters, including the ZTC, or
;             0 if a character is greater than 0FFh. In this case the destination contains the
;             characters in front of it and a ZTC.
; Note:       The buffers may overlap if the destination doesn't start above the source, so a string
;             can be converted in place.

OPTION PROC:NONE

.code
align 16
StrW2StrA proc pDstStrA:PTR, pSrcStrW:PTR
  jmp StrW2StrA_SCL
StrW2StrA endp

OPTION PROC:DEFAULT

end
