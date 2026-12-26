; ==================================================================================================
; Title:      StrLScanW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrLScanW_SCL, StrLScanW_SSE2 and StrLScanW_AVX2.
;                 ObjMem.inc selects one of them for the base name StrLScanW.
;               - Only the symbol StrLScanW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrLScanW_SCL proto :PTR, :WORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLScanW
; Purpose:    Scan from the beginning of a string for a character.
; Arguments:  Arg1: -> String.
;             Arg2: Character to search for.
; Return:     rax -> Character address or NULL if not found. The ZTC is never found.

OPTION PROC:NONE

.code
align 16
StrLScanW proc pString:PTR, cChar:WORD
  jmp StrLScanW_SCL
StrLScanW endp

OPTION PROC:DEFAULT

end
