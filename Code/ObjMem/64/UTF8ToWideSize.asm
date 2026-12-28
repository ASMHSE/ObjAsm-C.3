; ==================================================================================================
; Title:      UTF8ToWideSize.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, June 2025
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by UTF8ToWideSize_SCL, UTF8ToWideSize_SSE2 and UTF8ToWideSize_AVX2.
;                 ObjMem.inc selects one of them for the base name UTF8ToWideSize.
;               - Only the symbol UTF8ToWideSize is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

UTF8ToWideSize_SCL proto :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  UTF8ToWideSize
; Purpose:    Calculate the amount of memory needed to store the converted WIDE string from a
;             UTF8 stream.
; Arguments:  Arg1: -> Source UTF8 BYTE stream. Must be zero terminated.
; Return:     eax = Number of BYTEs required. Zero if failed.
; Notes:      The ZTC is always included in size calculations.
;             The returned value can only be zero if the procedure fails.

OPTION PROC:NONE

.code
align 16
UTF8ToWideSize proc p1:PTR
  jmp UTF8ToWideSize_SCL
UTF8ToWideSize endp

OPTION PROC:DEFAULT

end
