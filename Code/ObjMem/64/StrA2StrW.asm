; ==================================================================================================
; Title:      StrA2StrW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrA2StrW_SCL, StrA2StrW_SSE2 and StrA2StrW_AVX2. ObjMem.inc selects
;                 one of them for the base name StrA2StrW.
;               - Only the symbol StrA2StrW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrA2StrW_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrA2StrW
; Purpose:    Convert an ANSI string into a WIDE string. Each BYTE is zero extended to a WORD, no
;             code page is used.
; Arguments:  Arg1: -> Destination WIDE string buffer.
;             Arg2: -> Source ANSI string.
; Return:     eax = Number of characters, excluding the ZTC.
; Note:       The buffers may overlap if the destination doesn't start below the source, so a string
;             can be converted in place.

OPTION PROC:NONE

.code
align 16
StrA2StrW proc pDstStrW:PTR, pSrcStrA:PTR
  jmp StrA2StrW_SCL
StrA2StrW endp

OPTION PROC:DEFAULT

end
