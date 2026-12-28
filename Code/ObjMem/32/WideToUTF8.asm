; ==================================================================================================
; Title:      WideToUTF8.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.1, February 2020
;               - Initial release.
;             Version C.1.2, December 2026
;               - Replaced by WideToUTF8_SCL, WideToUTF8_SSE2 and WideToUTF8_AVX2.
;                 ObjMem.inc selects one of them for the base name WideToUTF8.
;               - Only the symbol WideToUTF8 is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; Links:      https://en.wikipedia.org/wiki/UTF-8
;             https://en.wikipedia.org/wiki/UTF-16
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

WideToUTF8_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  WideToUTF8
; Purpose:    Convert an WIDE string to an UTF8 encoded stream.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: -> Source WIDE string.
;             Arg3: Destination buffer size in BYTEs.
; Return:     eax = Number of BYTEs written.
;             ecx = 0: succeeded
;                   1: buffer full
; Notes:      - The destination stream is always zero terminated.

OPTION PROC:NONE

.code
align 16
WideToUTF8 proc p1:PTR, p2:PTR, dSize:DWORD
  jmp WideToUTF8_SCL
WideToUTF8 endp

OPTION PROC:DEFAULT

end
