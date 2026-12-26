; ==================================================================================================
; Title:      StrCScanA.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - The string is only measured up to dMaxCount.
;             Version C.1.2, December 2026
;               - Replaced by StrCScanA_SCL, StrCScanA_SSE2 and StrCScanA_AVX2.
;                 ObjMem.inc selects one of them for the base name StrCScanA.
;               - Only the symbol StrCScanA is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrCScanA_SCL proto :PTR, :DWORD, :BYTE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCScanA
; Purpose:    Scan from the beginning of a string for a character with length limitation.
;             Characters beyond dMaxChars are not evaluated, so the string may have no ZTC there.
; Arguments:  Arg1: -> String.
;             Arg2: Maximal character count. -1 = no limitation.
;             Arg3: Character to search for.
; Return:     rax -> Character address or NULL if not found. The ZTC is never found.

OPTION PROC:NONE

.code
align 16
StrCScanA proc pString:PTR, dMaxChars:DWORD, cChar:BYTE
  jmp StrCScanA_SCL
StrCScanA endp

OPTION PROC:DEFAULT

end
