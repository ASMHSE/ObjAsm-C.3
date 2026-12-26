; ==================================================================================================
; Title:      StrLScanA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrLScanA_SCL, StrLScanA_SSE2 and StrLScanA_AVX2.
;                 ObjMem.inc selects one of them for the base name StrLScanA.
;               - Only the symbol StrLScanA is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrLScanA_SCL proto :PTR, :BYTE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLScanA
; Purpose:    Scan from the beginning of a string for a character.
; Arguments:  Arg1: -> String.
;             Arg2: Character to search for.
; Return:     eax -> Character address or NULL if not found. The ZTC is never found.

OPTION PROC:NONE

.code
align 16
StrLScanA proc pString:PTR, cChar:BYTE
  jmp StrLScanA_SCL
StrLScanA endp

OPTION PROC:DEFAULT

end
