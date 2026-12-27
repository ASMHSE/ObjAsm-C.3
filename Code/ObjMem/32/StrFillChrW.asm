; ==================================================================================================
; Title:      StrFillChrW.asm
; Author:     G. Friedrich
; Version:    C.1.3
; Notes:      Version C.1.2, December 2020
;               - Initial release.
;             Version C.1.3, December 2026
;               - Replaced by StrFillChrW_SCL, StrFillChrW_SSE2 and StrFillChrW_AVX.
;                 ObjMem.inc selects one of them for the base name StrFillChrW.
;               - Only the symbol StrFillChrW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrFillChrW_SCL proto :PTR, :DWORD, :WORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrFillChrW
; Purpose:    Fill a preallocated String with a character.
; Arguments:  Arg1: -> StringW.
;             Arg2: Character count.
;             Arg3: WIDE character.
; Return:     Nothing.
; Note:       The procedure sets after dCount chars a ZTC.

OPTION PROC:NONE

.code
align 16
StrFillChrW proc pString:PTR, dCount:DWORD, cChar:WORD
  jmp StrFillChrW_SCL
StrFillChrW endp

OPTION PROC:DEFAULT

end
