; ==================================================================================================
; Title:      StrFillChrA.asm
; Author:     G. Friedrich
; Version:    C.1.3
; Notes:      Version C.1.2, December 2020
;               - Initial release.
;             Version C.1.3, December 2026
;               - Replaced by StrFillChrA_SCL, StrFillChrA_SSE2 and StrFillChrA_AVX.
;                 ObjMem.inc selects one of them for the base name StrFillChrA.
;               - Only the symbol StrFillChrA is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrFillChrA_SCL proto :PTR, :DWORD, :BYTE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrFillChrA
; Purpose:    Fill a preallocated String with a character.
; Arguments:  Arg1: -> StringA.
;             Arg2: Character count.
;             Arg3: ANSI character.
; Return:     Nothing.
; Note:       The procedure sets after dCount chars a ZTC.

OPTION PROC:NONE

.code
align 16
StrFillChrA proc pString:PTR, dCount:DWORD, cChar:BYTE
  jmp StrFillChrA_SCL
StrFillChrA endp

OPTION PROC:DEFAULT

end
