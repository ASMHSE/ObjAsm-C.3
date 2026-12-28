; ==================================================================================================
; Title:      WideToUTF8Size.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, June 2025
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by WideToUTF8Size_SCL, WideToUTF8Size_SSE2 and WideToUTF8Size_AVX2.
;                 ObjMem.inc selects one of them for the base name WideToUTF8Size.
;               - Only the symbol WideToUTF8Size is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

WideToUTF8Size_SCL proto :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  WideToUTF8Size
; Purpose:    Calculate the amount of memory needed to store the converted UTF8 stream from a
;             WIDE string.
; Arguments:  Arg1: -> Source WIDE string. Must be zero terminated.
; Return:     eax = Number of BYTEs required. Zero if failed.
; Notes:      The ZTC is always included in size calculations.
;             The returned value can only be zero if the procedure fails.

OPTION PROC:NONE

.code
align 16
WideToUTF8Size proc p1:PTR
  jmp WideToUTF8Size_SCL
WideToUTF8Size endp

OPTION PROC:DEFAULT

end
