; ==================================================================================================
; Title:      StrRScanW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrRScanW_SCL, StrRScanW_SSE2 and StrRScanW_AVX2.
;                 ObjMem.inc selects one of them for the base name StrRScanW.
;               - Only the symbol StrRScanW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrRScanW_SCL proto :PTR, :WORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrRScanW
; Purpose:    Scan from the end of a string for a character.
; Arguments:  Arg1: -> String.
;             Arg2: Character to search for.
; Return:     eax -> Character address or NULL if not found. The ZTC is never found.

OPTION PROC:NONE

.code
align 16
StrRScanW proc pString:PTR, cChar:WORD
  jmp StrRScanW_SCL
StrRScanW endp

OPTION PROC:DEFAULT

end
